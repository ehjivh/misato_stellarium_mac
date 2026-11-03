
#
# index.json をアップデートする方法
#

・アステリズムの編集
  asterism_lines.json.src.txt を変更する

・index.json を生成
  $ make
  ※cygwin または w64devkit で動作する

・差分を確認する
  $ make show_diff | less

