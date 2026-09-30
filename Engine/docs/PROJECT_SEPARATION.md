# NemoEngine と Game のプロジェクト分離

## 現在の構成

```text
CG2_DirectXGame.slnx
├─ NemoEngine.vcxproj                       Static Library
│  ├─ Engine/include/NemoEngine             公開ヘッダー
│  ├─ Engine/src                            内部ヘッダーと実装
│  ├─ externals/imgui                       Debug用のEngine内部実装
│  ├─ externals/json                        Engine内部依存
│  └─ Shaders                               Engineの描画資産
│
├─ CG2_DirectXGame.vcxproj                  Application
│  ├─ Game                                  ゲーム固有コード
│  └─ main.cpp                              エントリーポイント
│
└─ DirectXTex_Desktop_2022_Win10.vcxproj    Third Party Library
```

ビルド依存は次の一方向になっている。

```text
CG2_DirectXGame.exe
        ↓ ProjectReference
NemoEngine.lib
        ↓ ProjectReference
DirectXTex.lib
```

Engine は Game を参照しない。Game は NemoEngine の公開ヘッダーと静的ライブラリを利用する。

## `include` と `src` の意味

`Engine/include/NemoEngine` は、Game が利用してよい契約である。Game Project の追加インクルードディレクトリには `Engine/include` だけを登録している。

```cpp
#include <NemoEngine/NemoEngine.h>
#include <NemoEngine/Assets/Model/Model.h>
```

`Engine/src` は、Renderer、GraphicsDevice、SceneManagerなどの実装詳細である。NemoEngine Projectだけが検索でき、Game Projectからは検索できない。

```cpp
// Engine内部では使用できる
#include "Graphics/Renderer/Renderer.h"

// Gameからは検索できない
#include "Graphics/Renderer/Renderer.h"
```

この制限は命名規則だけではなく、Visual Studioのインクルードパスによってコンパイル時に強制される。

## Static Libraryにした理由

NemoEngine Projectの出力は`NemoEngine.lib`である。Static Libraryには`main`や`WinMain`がなく、単独では起動しない。Engineの各`.cpp`をコンパイルした結果を一つにまとめ、Applicationが最終リンク時に取り込む。

```text
Engineの.cpp ──compile──> .obj ──archive──> NemoEngine.lib
Gameの.cpp   ──compile──> .obj

Gameの.obj + NemoEngine.lib + DirectXTex.lib
                    └────link────> CG2_DirectXGame.exe
```

この構成により、Gameの実装を変更しても、変更のないEngineのソースを毎回コンパイルする必要がなくなる。また、Engine単体でビルドできるため、Gameへの逆依存を発見できる。

## DebugとRelease

DebugではNemoEngine側だけがImGuiの`.cpp`をコンパイルする。ApplicationはImGuiのソースやインクルードディレクトリを所有しない。

Debugでは両プロジェクトに`USE_IMGUI`を定義し、公開ヘッダーの条件付き宣言が一致するようにしている。Releaseでは`USE_IMGUI`を定義せず、ImGuiの`.cpp`もビルド対象外になる。

両プロジェクトのRuntime Libraryも合わせている。

```text
Debug   : MultiThreadedDebug (/MTd)
Release : MultiThreaded      (/MT)
```

この設定が異なると、メモリ確保・STL・デバッグランタイムの不一致によるリンクエラーや未定義動作の原因になる。

## DirectXTexとシステムライブラリ

DirectXTexはNemoEngineが直接利用するため、NemoEngine ProjectがProjectReferenceを持つ。ApplicationはNemoEngineだけを直接参照し、依存関係を通じてDirectXTexも最終リンクへ渡される。

`d3d12.lib`などはEngineの`.cpp`にある`#pragma comment(lib, ...)`から最終リンクへ伝わる。Media Foundationのライブラリは現在ApplicationのLink設定に残している。

## ResourcesとShaders

実行ファイルを作るのはApplication Projectなので、ビルド後の配置処理もApplication側が担当する。

- `dxcompiler.dll`と`dxil.dll`を実行ファイルの隣へコピー
- `resources`を出力先へコピー
- `Shaders`を出力先へコピー

ShadersはNemoEngine Project内に表示されるが、実行時配置の責任は最終成果物を作るApplication側にある。

## ファイルを追加するときの判断

### Engineの公開機能

Gameが型や関数を直接利用する場合は、ヘッダーを`Engine/include/NemoEngine`へ置く。実装`.cpp`は`Engine/src`へ置き、NemoEngine Projectへ登録する。

### Engineの内部実装

Renderer、Manager、DirectX固有型などは、ヘッダーも`.cpp`も`Engine/src`へ置き、NemoEngine Projectへ登録する。

### Game固有機能

プレイヤー、敵、ゲーム用Scene、Game固有Factoryなどは`Game`へ置き、CG2_DirectXGame Projectへ登録する。

## 現在も残っている境界問題

プロジェクトは分離できたが、公開APIが完成したわけではない。主な残件は`Engine/API_BOUNDARY_TODO.md`で管理する。

- `AssetsHandle.h`がDirectX 12の型を公開している
- `Input.h`がWindows、DirectInput、XInputの実装を公開している
- Behavior Treeの公開ヘッダーがEditor内部ヘッダーを参照している
- `CollisionInformation.h`がGame側の`Collider`という名前を前提にしている
- Model/Spriteなど一部の公開型には、まだDirectX 12由来の型が残っている

これらは「別プロジェクトとしてビルドできるか」と「良い公開APIになっているか」の違いである。現在は前者を達成し、後者を一項目ずつ改善していく段階にある。
