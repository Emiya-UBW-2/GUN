@echo off
setlocal

echo サブディレクトリを含むすべての .h, .hpp, .cpp ファイルを UTF-8 (BOM付き) に変換します。
echo ※元のファイルは上書きされるため、事前にバックアップを取ることを強く推奨します。
pause

powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$encFrom = [System.Text.Encoding]::GetEncoding('Shift_JIS');" ^
  "$encTo = New-Object System.Text.UTF8Encoding($true);" ^
  "Get-ChildItem -Include *.h, *.hpp, *.cpp -Recurse | ForEach-Object {" ^
  "  $content = [System.IO.File]::ReadAllText($_.FullName, $encFrom);" ^
  "  [System.IO.File]::WriteAllText($_.FullName, $content, $encTo);" ^
  "  Write-Host ('変換完了: ' + $_.FullName)" ^
  "}"

echo すべての処理が完了しました。
pause