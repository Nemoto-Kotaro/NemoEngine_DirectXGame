# ゲームプロジェクトの追加

リポジトリ直下の PowerShell で実行します。

```powershell
.\Tool\New_GameProject.ps1 -Name ShootingGame
```

`GameProject/ShootingGame/` を作り、ソリューションに登録します。名前は英字で始め、英数字と `_` を使用してください。既存の同名プロジェクトは上書きしません。

変更せずに確認する場合は `-DryRun` を付けます。生成後は Visual Studio でソリューションを再読み込みし、新しいプロジェクトをスタートアップに指定してください。
