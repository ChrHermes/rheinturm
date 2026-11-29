#!/usr/bin/env python3
import json
from pathlib import Path
from jsonschema import Draft202012Validator
root=Path(__file__).resolve().parents[1]
for name in ['config','mapping']:
 schema=json.loads((root/f'shared/schemas/{name}.v1.json').read_text());Draft202012Validator.check_schema(schema);validator=Draft202012Validator(schema)
 files=list((root/'shared/fixtures').glob('config.*.json')) if name=='config' else list((root/'shared/fixtures').glob('mapping-*.json'))
 for path in files:validator.validate(json.loads(path.read_text()))
print('JSON schemas and versioned configuration/mapping fixtures valid')
