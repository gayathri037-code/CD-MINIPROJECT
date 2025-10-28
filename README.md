# XML/HTML Parser (C, SDG 9)

Minimal XML/HTML parser in pure C with a CLI to pretty-print a DOM-like tree and show basic statistics. Useful as a mini-project for SDG 9 (Industry, Innovation and Infrastructure) showcasing lightweight, standards-inspired tooling.

## Features
- Parses a subset of XML and HTML
- Handles start tags, end tags, self-closing tags, text nodes
- Treats common HTML void tags as self-closing (`br,img,hr,input,meta,link,source,area,base,col,embed,param,track,wbr`)
- Builds a small in-memory tree (node name, text, children)
- CLI options: pretty-print tree or show tag counts

## Build
```bash
cmake -S . -B build
cmake --build build
```

## Run
```bash
# Pretty tree
build\xmlhtml_parser.exe --tree path\to\file.html

# Statistics
build\xmlhtml_parser.exe --stats path\to\file.xml
```

## SDG 9 Note
- Demonstrates low-dependency, efficient parsing suitable for constrained environments.
- Encourages local infrastructure and tooling development in education and labs.
