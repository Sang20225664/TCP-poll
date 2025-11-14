#!/bin/bash

# List all files in the current directory and subdirectories, excluding .vscode folder
find . -type f ! -path "*/.vscode/*" | while read file; do
  echo "===== $file ====="
  cat "$file"
  echo ""
  echo "===================="
  echo ""
done