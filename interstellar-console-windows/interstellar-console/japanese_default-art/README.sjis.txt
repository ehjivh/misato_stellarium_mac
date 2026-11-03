
#
# index.json をアップデートする方法
#

・星座線の編集
  constellationship.fab (提供: Beyond 星空案内人講座 様) を変更する。
  ※Stellarium-v24.4 まではこの形式のファイルがそのまま使えたが、
    v25 からは json 形式になったので、後ほどスクリプトで変換する

・アステリズムの編集
  asterism_lines.json.src.txt を変更する

・index.json を生成
  $ make
  ※cygwin または w64devkit で動作する

・差分を確認する
  $ make show_diff | less

