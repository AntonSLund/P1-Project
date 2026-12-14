#!/bin/bash

set -xe

# Fetch zip file with CUAD data
wget https://github.com/The-Atticus-Project/cuad/raw/refs/heads/main/data.zip

# Extract files
mkdir -p cuad
unzip data.zip -d cuad/

rm data.zip

# Concat all contracts into one cuad.txt
echo "
    const text = await Deno.readTextFile(Deno.args[0]);

    const parsed = JSON.parse(text);

    for (const entry of parsed.data) {
        console.log(entry.paragraphs[0].context);
    }
" | deno run -R - cuad/CUADv1.json > cuad.txt


