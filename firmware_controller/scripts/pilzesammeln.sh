SEARCH_DIR="${1:-.}"
OUTPUT_FILE="all_protos.proto"

rm -f "$OUTPUT_FILE"

find "$SEARCH_DIR" -type f -name "*.proto" | sort | while read -r file; do
    echo "// -- $file" >> "$OUTPUT_FILE"
    cat "$file" >> "$OUTPUT_FILE"
    echo -e "\n" >> "$OUTPUT_FILE"
done