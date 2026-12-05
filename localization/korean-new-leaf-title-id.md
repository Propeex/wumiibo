# Korean New Leaf game detection

Hardware report: Korean Kirby title is displayed normally, but New Leaf is absent even in upstream Wumiibo. The original Korean New Leaf CTR-P-EGDK title ID 0004000000086500 was missing from both game ID databases; Korean Welcome amiibo CTR-P-EAAK 0004000000199000 was already present. Add the missing base-title ID to both databases and preserve it as a runtime alias when cached upstream game IDs are loaded. New Leaf must have the official amiibo+ update to actually use amiibo.

References: https://caramelkat.github.io/Nintendo-eShop-Title-DB/ ; https://hshop.erista.me/t/1746 (title metadata only); https://github.com/hax0kartik/3dsdb/blob/master/jsons/list_KR.json

Hardware detection still needs verification. The game may be on a card or have another title ID; do not assume the user's exact installed version until confirmed.
