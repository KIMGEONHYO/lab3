import os
from urllib.parse import parse_qs

query = parse_qs(os.environ.get("QUERY_STRING", ""))
name = query.get("name", ["Guest"])[0]

print("Content-Type: text/plain; charset=utf-8")
print()
print(f"Hello, {name}! This response came from the CGI program.")
