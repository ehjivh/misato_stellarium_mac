
JSON_SRC = index.orig-v25.4.json

index.json::
	sh replace_english-const-names.sh $(JSON_SRC) --bootes-only > index.json.tmp0
	sh replace_const-lines.sh index.json.tmp0 constellationship.fab > index.json.tmp1
	sh replace_asterism.sh index.json.tmp1 asterism_lines.json.src.txt > index.json

table::
	sh output_native-english-table.sh $(JSON_SRC) > native-english-table.utf-8.txt

show_diff::
	diff -u $(JSON_SRC) index.json

