#include "MeshManager.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include <numbers>

namespace NemoEngine {

void MeshManager::Initialize(GraphicsDevice* graphicsDevice) {
	graphicsDevice_ = graphicsDevice;
	CreateQuadMash(graphicsDevice);
	CreateTriangle(graphicsDevice);
	CreateSphere(graphicsDevice);
	CreateCube(graphicsDevice);
	CreateCylinder(graphicsDevice);
	CreateTunnelMesh(graphicsDevice);
}

void MeshManager::Finalize() {
	modelMeshCache_.clear();
	meshes_.clear();
	graphicsDevice_ = nullptr;
}

MeshHandle MeshManager::GetMeshHandle(PrimitiveType primitiveType) {
	MeshHandle mesh;
	mesh.handle = &meshes_.at(primitiveType);
	return mesh;
}



MeshHandle MeshManager::CreateModelMesh(std::vector<VertexData> vertices, const std::string& key) {
	std::unordered_map<std::string, MeshResource>::iterator it
		= modelMeshCache_.find(key);

	if (it != modelMeshCache_.end()) {
		MeshHandle mesh;
		mesh.handle = &it->second;
		return mesh;
	}

	MeshResource modelResource;
	modelResource.vertexLayout_ = VertexLayout::PositionUVNormal;
	modelResource.vertexResource_ = graphicsDevice_->CreateBufferResource(sizeof(VertexData) * vertices.size());

	assert(!vertices.empty());

	//頂点バッファビューを作成
	modelResource.vertexBufferView_.BufferLocation = modelResource.vertexResource_->GetGPUVirtualAddress();//リソースの先頭をアドレスから使う
	modelResource.vertexBufferView_.SizeInBytes = UINT(sizeof(VertexData) * vertices.size());//使用するリソースのサイズは頂点の数
	modelResource.vertexBufferView_.StrideInBytes = sizeof(VertexData);//1頂点あたりのサイズ

	//Resourceにデータを1書きこむ
	//書きこむためのアドレスを取得
	modelResource.vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&modelResource.vertexData_));
	std::memcpy(modelResource.vertexData_, vertices.data(), sizeof(VertexData) * vertices.size());

	//使ってないのでnullptr
	modelResource.indexResource_ = nullptr;
	modelResource.indexBufferView_ = {}; // すべてゼロで初期化

	modelResource.indexCount = static_cast<uint32_t>(vertices.size());

	modelMeshCache_[key] = modelResource;
	MeshHandle mesh;
	mesh.handle = &modelMeshCache_[key];
	return mesh;
}

MeshHandle MeshManager::CreateModelMesh(std::vector<VertexPositionNormal> vertices, const std::string& key) {
	auto it = modelMeshCache_.find(key);
	if (it != modelMeshCache_.end()) {
		MeshHandle mesh;
		mesh.handle = &it->second;
		return mesh;
	}

	assert(!vertices.empty());
	MeshResource modelResource;
	modelResource.vertexLayout_ = VertexLayout::PositionNormal;
	modelResource.vertexResource_ = graphicsDevice_->CreateBufferResource(sizeof(VertexPositionNormal) * vertices.size());
	modelResource.vertexBufferView_.BufferLocation = modelResource.vertexResource_->GetGPUVirtualAddress();
	modelResource.vertexBufferView_.SizeInBytes = UINT(sizeof(VertexPositionNormal) * vertices.size());
	modelResource.vertexBufferView_.StrideInBytes = sizeof(VertexPositionNormal);
	void* mapped = nullptr;
	modelResource.vertexResource_->Map(0, nullptr, &mapped);
	std::memcpy(mapped, vertices.data(), sizeof(VertexPositionNormal) * vertices.size());
	modelResource.indexResource_ = nullptr;
	modelResource.indexBufferView_ = {};
	modelResource.indexCount = static_cast<uint32_t>(vertices.size());

	modelMeshCache_[key] = modelResource;
	MeshHandle mesh;
	mesh.handle = &modelMeshCache_[key];
	return mesh;
}

MeshResource MeshManager::CreateMesh(uint32_t vertexCount, uint32_t vertexIndexCount) {
	MeshResource mesh;
	mesh.vertexLayout_ = VertexLayout::PositionUVNormal;
	mesh.vertexResource_ = graphicsDevice_->CreateBufferResource(sizeof(VertexData) * vertexCount);
	mesh.vertexBufferView_.BufferLocation = mesh.vertexResource_->GetGPUVirtualAddress();
	mesh.vertexBufferView_.SizeInBytes = sizeof(VertexData) * vertexCount;
	mesh.vertexBufferView_.StrideInBytes = sizeof(VertexData);
	mesh.vertexData_ = nullptr;
	mesh.vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&mesh.vertexData_));

	if (vertexIndexCount == 0) {
		mesh.indexResource_ = nullptr;
		mesh.indexBufferView_ = {}; // すべてゼロで初期化
		mesh.indexCount = 3;

		return mesh;
	}

	mesh.indexResource_ = graphicsDevice_->CreateBufferResource(sizeof(uint32_t) * vertexIndexCount);
	mesh.indexBufferView_.BufferLocation = mesh.indexResource_->GetGPUVirtualAddress();
	mesh.indexBufferView_.SizeInBytes = sizeof(uint32_t) * vertexIndexCount;
	mesh.indexBufferView_.Format = DXGI_FORMAT_R32_UINT;//indexはuint32_tとする

	mesh.indexData_ = nullptr;
	mesh.indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&mesh.indexData_));
	mesh.indexCount = vertexIndexCount;

	return mesh;
}

void MeshManager::CreateQuadMash(GraphicsDevice* graphicsDevice) {
	MeshResource quadMesh = CreateMesh(4, 6);

	//Spriteを形作る。
	quadMesh.vertexData_[0].position = { -0.5f,  0.5f, 0.0f, 1.0f };
	quadMesh.vertexData_[0].texcoord = { 0.0f,0.0f };
	quadMesh.vertexData_[0].normal = { 0.0f,0.0f,-1.0f };
	quadMesh.vertexData_[1].position = { -0.5f, -0.5f, 0.0f, 1.0f };
	quadMesh.vertexData_[1].texcoord = { 0.0f,1.0f };
	quadMesh.vertexData_[1].normal = { 0.0f,0.0f,-1.0f };
	quadMesh.vertexData_[2].position = { 0.5f,  0.5f, 0.0f, 1.0f };
	quadMesh.vertexData_[2].texcoord = { 1.0f,0.0f };
	quadMesh.vertexData_[2].normal = { 0.0f,0.0f,-1.0f };
	quadMesh.vertexData_[3].position = { 0.5f, -0.5f, 0.0f, 1.0f };
	quadMesh.vertexData_[3].texcoord = { 1.0f,1.0f };
	quadMesh.vertexData_[3].normal = { 0.0f,0.0f,-1.0f };

	//---------indexリソース---------
	quadMesh.indexData_[0] = 0; quadMesh.indexData_[1] = 2; quadMesh.indexData_[2] = 1;
	quadMesh.indexData_[3] = 1; quadMesh.indexData_[4] = 2; quadMesh.indexData_[5] = 3;


	meshes_[PrimitiveType::Quad] = quadMesh;
}



void MeshManager::CreateTriangle(GraphicsDevice* graphicsDevice) {
	MeshResource triangleMesh = CreateMesh(3, 0);

	//板なのでnormalは{0.0f,0.0f,-1.0f}
	triangleMesh.vertexData_[0].position = { -0.5f,-0.5f,0.0f,1.0f };
	triangleMesh.vertexData_[0].texcoord = { 0.0f,1.0f };
	triangleMesh.vertexData_[0].normal = { 0.0f,0.0f,-1.0f };
	triangleMesh.vertexData_[1].position = { 0.0f,0.5f,0.0f,1.0f };
	triangleMesh.vertexData_[1].texcoord = { 0.5f,0.0f };
	triangleMesh.vertexData_[1].normal = { 0.0f,0.0f,-1.0f };
	triangleMesh.vertexData_[2].position = { 0.5f,-0.5f,0.0f,1.0f };
	triangleMesh.vertexData_[2].texcoord = { 1.0f,1.0f };
	triangleMesh.vertexData_[2].normal = { 0.0f,0.0f,-1.0f };

	meshes_[PrimitiveType::Triangle] = triangleMesh;
}
void MeshManager::CreateSphere(GraphicsDevice* graphicsDevice) {

	// 現在は Collider の Skeleton 表示専用。デバッグ用途なので低分割でよい。
	const uint32_t kSphereSubdivision_ = 8;

	//==============vertex==============
	uint32_t vertexCount = kSphereSubdivision_ * kSphereSubdivision_ * 4;
	uint32_t vertexIndexCount = kSphereSubdivision_ * kSphereSubdivision_ * 6;

	MeshResource sphereMesh = CreateMesh(vertexCount, vertexIndexCount);

	//==============Dataの埋め込み==============

	const float theta = float(std::numbers::pi);
	const float phi = 2.0f * float(std::numbers::pi);
	const float kLatEvery = theta / float(kSphereSubdivision_);//θd
	const float kLonEvery = phi / float(kSphereSubdivision_);//φd

	for (uint32_t latIndex = 0; latIndex < kSphereSubdivision_; latIndex++) {
		float lat = -float(std::numbers::pi) / 2.0f + kLatEvery * float(latIndex);//現在の経度
		for (uint32_t lonIndex = 0; lonIndex < kSphereSubdivision_; lonIndex++) {
			uint32_t start = (latIndex * kSphereSubdivision_ + lonIndex) * 4;
			float lon = float(lonIndex) * kLonEvery;//現在の緯度

			//a
			sphereMesh.vertexData_[start].position.x = std::cosf(lat) * std::cosf(lon);
			sphereMesh.vertexData_[start].position.y = std::sinf(lat);
			sphereMesh.vertexData_[start].position.z = std::cosf(lat) * std::sinf(lon);
			sphereMesh.vertexData_[start].position.w = 1.0f;

			float u = float(lonIndex) / float(kSphereSubdivision_);
			float v = 1.0f - float(latIndex) / float(kSphereSubdivision_);
			sphereMesh.vertexData_[start].texcoord.x = u;
			sphereMesh.vertexData_[start].texcoord.y = v;

			//b
			sphereMesh.vertexData_[start + 1].position.x = std::cosf(lat + kLatEvery) * std::cosf(lon);
			sphereMesh.vertexData_[start + 1].position.y = std::sinf(lat + kLatEvery);
			sphereMesh.vertexData_[start + 1].position.z = std::cosf(lat + kLatEvery) * std::sinf(lon);
			sphereMesh.vertexData_[start + 1].position.w = 1.0f;

			u = float(lonIndex) / float(kSphereSubdivision_);
			v = 1.0f - float(latIndex + 1) / float(kSphereSubdivision_);
			sphereMesh.vertexData_[start + 1].texcoord.x = u;
			sphereMesh.vertexData_[start + 1].texcoord.y = v;

			//c
			sphereMesh.vertexData_[start + 2].position.x = std::cosf(lat) * std::cosf(lon + kLonEvery);
			sphereMesh.vertexData_[start + 2].position.y = std::sinf(lat);
			sphereMesh.vertexData_[start + 2].position.z = std::cosf(lat) * std::sinf(lon + kLonEvery);
			sphereMesh.vertexData_[start + 2].position.w = 1.0f;

			u = float(lonIndex + 1) / float(kSphereSubdivision_);
			v = 1.0f - float(latIndex) / float(kSphereSubdivision_);
			sphereMesh.vertexData_[start + 2].texcoord.x = u;
			sphereMesh.vertexData_[start + 2].texcoord.y = v;


			//d
			sphereMesh.vertexData_[start + 3].position.x = std::cosf(lat + kLatEvery) * std::cosf(lon + kLonEvery);
			sphereMesh.vertexData_[start + 3].position.y = std::sinf(lat + kLatEvery);
			sphereMesh.vertexData_[start + 3].position.z = std::cosf(lat + kLatEvery) * std::sinf(lon + kLonEvery);
			sphereMesh.vertexData_[start + 3].position.w = 1.0f;

			u = float(lonIndex + 1) / float(kSphereSubdivision_);
			v = 1.0f - float(latIndex + 1) / float(kSphereSubdivision_);
			sphereMesh.vertexData_[start + 3].texcoord.x = u;
			sphereMesh.vertexData_[start + 3].texcoord.y = v;

			for (uint32_t i = 0; i < 4; i++) {
				sphereMesh.vertexData_[start + i].normal.x = sphereMesh.vertexData_[start + i].position.x;
				sphereMesh.vertexData_[start + i].normal.y = sphereMesh.vertexData_[start + i].position.y;
				sphereMesh.vertexData_[start + i].normal.z = sphereMesh.vertexData_[start + i].position.z;
			}

			uint32_t iStart = (latIndex * kSphereSubdivision_ + lonIndex) * 6;
			uint32_t vStart = (latIndex * kSphereSubdivision_ + lonIndex) * 4;

			sphereMesh.indexData_[iStart] = vStart + 0;
			sphereMesh.indexData_[iStart + 1] = vStart + 1;
			sphereMesh.indexData_[iStart + 2] = vStart + 2;
			sphereMesh.indexData_[iStart + 3] = vStart + 1;
			sphereMesh.indexData_[iStart + 4] = vStart + 3;
			sphereMesh.indexData_[iStart + 5] = vStart + 2;
		}
	}

	meshes_[PrimitiveType::Sphere] = sphereMesh;
}

void MeshManager::CreateCube(GraphicsDevice* graphicsDevice) {
	MeshResource cubeMesh = CreateMesh(24, 36);

	const Vector3 normals[] = {
		{ 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f, 1.0f },
		{ -1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f },
	};
	const Vector3 corners[][4] = {
		{ { -1.0f, -1.0f, -1.0f }, { -1.0f,  1.0f, -1.0f }, {  1.0f,  1.0f, -1.0f }, {  1.0f, -1.0f, -1.0f } },
		{ {  1.0f, -1.0f,  1.0f }, {  1.0f,  1.0f,  1.0f }, { -1.0f,  1.0f,  1.0f }, { -1.0f, -1.0f,  1.0f } },
		{ { -1.0f, -1.0f,  1.0f }, { -1.0f,  1.0f,  1.0f }, { -1.0f,  1.0f, -1.0f }, { -1.0f, -1.0f, -1.0f } },
		{ {  1.0f, -1.0f, -1.0f }, {  1.0f,  1.0f, -1.0f }, {  1.0f,  1.0f,  1.0f }, {  1.0f, -1.0f,  1.0f } },
		{ { -1.0f,  1.0f, -1.0f }, { -1.0f,  1.0f,  1.0f }, {  1.0f,  1.0f,  1.0f }, {  1.0f,  1.0f, -1.0f } },
		{ { -1.0f, -1.0f,  1.0f }, { -1.0f, -1.0f, -1.0f }, {  1.0f, -1.0f, -1.0f }, {  1.0f, -1.0f,  1.0f } },
	};

	for (uint32_t face = 0; face < 6; ++face) {
		const uint32_t start = face * 4;
		for (uint32_t vertex = 0; vertex < 4; ++vertex) {
			cubeMesh.vertexData_[start + vertex].position = { corners[face][vertex].x, corners[face][vertex].y, corners[face][vertex].z, 1.0f };
			cubeMesh.vertexData_[start + vertex].normal = normals[face];
			cubeMesh.vertexData_[start + vertex].texcoord = { vertex == 1 || vertex == 2 ? 1.0f : 0.0f, vertex >= 2 ? 0.0f : 1.0f };
		}

		const uint32_t index = face * 6;
		cubeMesh.indexData_[index + 0] = start + 0;
		cubeMesh.indexData_[index + 1] = start + 1;
		cubeMesh.indexData_[index + 2] = start + 2;
		cubeMesh.indexData_[index + 3] = start + 0;
		cubeMesh.indexData_[index + 4] = start + 2;
		cubeMesh.indexData_[index + 5] = start + 3;
	}

	meshes_[PrimitiveType::Cube] = cubeMesh;
}

void MeshManager::CreateCylinder(GraphicsDevice* graphicsDevice) {
	constexpr uint32_t kSubdivision = 12;
	constexpr float kRadius = 1.0f;
	constexpr float kHalfHeight = 1.0f;
	constexpr uint32_t kVerticesPerSection = 12; // 側面2三角形、上下の蓋を各1三角形。

	MeshResource cylinderMesh = CreateMesh(kSubdivision * kVerticesPerSection, kSubdivision * kVerticesPerSection);
	uint32_t vertexIndex = 0;

	auto SetVertex = [&cylinderMesh, &vertexIndex](const Vector3& position, const Vector3& normal, const Vector2& uv) {
		cylinderMesh.vertexData_[vertexIndex].position = { position.x, position.y, position.z, 1.0f };
		cylinderMesh.vertexData_[vertexIndex].normal = normal;
		cylinderMesh.vertexData_[vertexIndex].texcoord = uv;
		cylinderMesh.indexData_[vertexIndex] = vertexIndex;
		++vertexIndex;
	};

	for (uint32_t segment = 0; segment < kSubdivision; ++segment) {
		const float angle0 = (2.0f * std::numbers::pi_v<float> * segment) / kSubdivision;
		const float angle1 = (2.0f * std::numbers::pi_v<float> * (segment + 1)) / kSubdivision;
		const Vector3 bottom0 = { std::cos(angle0) * kRadius, -kHalfHeight, std::sin(angle0) * kRadius };
		const Vector3 bottom1 = { std::cos(angle1) * kRadius, -kHalfHeight, std::sin(angle1) * kRadius };
		const Vector3 top0 = { bottom0.x, kHalfHeight, bottom0.z };
		const Vector3 top1 = { bottom1.x, kHalfHeight, bottom1.z };
		const Vector3 normal0 = Vector3Math::Normalize(Vector3{ bottom0.x, 0.0f, bottom0.z });
		const Vector3 normal1 = Vector3Math::Normalize(Vector3{ bottom1.x, 0.0f, bottom1.z });

		// 側面
		SetVertex(bottom0, normal0, { float(segment) / kSubdivision, 1.0f });
		SetVertex(top0, normal0, { float(segment) / kSubdivision, 0.0f });
		SetVertex(top1, normal1, { float(segment + 1) / kSubdivision, 0.0f });
		SetVertex(bottom0, normal0, { float(segment) / kSubdivision, 1.0f });
		SetVertex(top1, normal1, { float(segment + 1) / kSubdivision, 0.0f });
		SetVertex(bottom1, normal1, { float(segment + 1) / kSubdivision, 1.0f });

		// 上面
		SetVertex({ 0.0f, kHalfHeight, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.5f, 0.5f });
		SetVertex(top0, { 0.0f, 1.0f, 0.0f }, { bottom0.x * 0.5f + 0.5f, bottom0.z * 0.5f + 0.5f });
		SetVertex(top1, { 0.0f, 1.0f, 0.0f }, { bottom1.x * 0.5f + 0.5f, bottom1.z * 0.5f + 0.5f });

		// 下面
		SetVertex({ 0.0f, -kHalfHeight, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.5f, 0.5f });
		SetVertex(bottom1, { 0.0f, -1.0f, 0.0f }, { bottom1.x * 0.5f + 0.5f, bottom1.z * 0.5f + 0.5f });
		SetVertex(bottom0, { 0.0f, -1.0f, 0.0f }, { bottom0.x * 0.5f + 0.5f, bottom0.z * 0.5f + 0.5f });
	}

	meshes_[PrimitiveType::Cylinder] = cylinderMesh;
}




void MeshManager::CreateTunnelMesh(GraphicsDevice* graphicsDevice) {
	//三角形を複数並べて頂点を結んでつくる。
	const float length = 100.0f;
	const float radius = 5.0f;

	const uint32_t stacks = 64;

	//1枚当たりの回転量と縮小量
	const float rotateStep = 0.08f;
	const float scaleRate = 0.92f;

	const uint32_t vertexCount = (stacks + 1) * 3;
	const uint32_t indexCount = stacks * 18 + 3;

	MeshResource tunnelMesh = CreateMesh(vertexCount, indexCount);

	uint32_t vIndex = 0;


	for (uint32_t stack = 0; stack <= stacks; stack++) {

		float t = static_cast<float>(stack);

		float z = (length / static_cast<float>(stacks)) * t;
		float scale = std::pow(scaleRate, t);

		float angle = rotateStep * t;

		float cosAngle = std::cos(angle);
		float sinAngle = std::sin(angle);

		//三角形
		Vector2 base[3] = {
			{ 0.0f, 1.0f },
			{ -0.8660254f, -0.5f },
			{ 0.8660254f, -0.5f }
		};

		for (uint32_t i = 0; i < 3; i++) {

			float x = base[i].x * radius * scale;
			float y = base[i].y * radius * scale;

			float rotatedX = x * cosAngle - y * sinAngle;
			float rotatedY = x * sinAngle + y * cosAngle;

			tunnelMesh.vertexData_[vIndex].position =
			{
				rotatedX,
				rotatedY,
				z,
				1.0f
			};


			float u = static_cast<float>(i) / 3.0f;
			float v = static_cast<float>(stack) / static_cast<float>(stacks);

			tunnelMesh.vertexData_[vIndex].texcoord =
			{
				u,
				v
			};

			Vector3 normal =
			{
				-rotatedX,
				-rotatedY,
				0.0f
			};

			normal = Vector3Math::Normalize(normal);

			tunnelMesh.vertexData_[vIndex].normal = normal;

			vIndex++;
		}
	}

	uint32_t iIndex = 0;

	for (uint32_t stack = 0; stack < stacks; stack++) {
		//今の面と次の面を結ぶ
		uint32_t current = stack * 3;
		uint32_t next = (stack + 1) * 3;

		//四角形3面
		for (uint32_t edge = 0; edge < 3; edge++) {

			uint32_t a = current + edge;
			uint32_t b = current + ((edge + 1) % 3);

			uint32_t c = next + edge;
			uint32_t d = next + ((edge + 1) % 3);
			tunnelMesh.indexData_[iIndex++] = a;
			tunnelMesh.indexData_[iIndex++] = c;
			tunnelMesh.indexData_[iIndex++] = b;

			tunnelMesh.indexData_[iIndex++] = d;
			tunnelMesh.indexData_[iIndex++] = b;
			tunnelMesh.indexData_[iIndex++] = c;
		}
	}

	uint32_t last = stacks * 3;

	tunnelMesh.indexData_[iIndex++] = last + 2;
	tunnelMesh.indexData_[iIndex++] = last + 1;
	tunnelMesh.indexData_[iIndex++] = last + 0;

	meshes_[PrimitiveType::Tunnel] = tunnelMesh;

}

} // namespace NemoEngine
