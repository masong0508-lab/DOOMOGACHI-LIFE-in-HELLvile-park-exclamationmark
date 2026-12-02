from base import *
from urllib.parse import urlparse
syn = [c for c in cards if c["confidence"] == "synopsis"]
cnt = collections.Counter()
other = []
for c in syn:
    hosts = sorted({urlparse(s.get("url", "")).netloc for s in c.get("sources", [])})
    wiki = any("wikipedia.org" in h for h in hosts)
    cnt[wiki] += 1
    if not wiki:
        other.append((c["series"][:40], c["episode"], hosts))
print("synopsis cards citing wikipedia:", cnt[True], "not:", cnt[False])
for o in other: print("  ", o)
# all hosts among synopsis cards
print(collections.Counter(h for c in syn for h in {urlparse(s.get("url","")).netloc for s in c.get("sources", [])}))
