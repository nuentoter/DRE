# Evidence foundation v1

Run from research/drem-plus with Python 3.11+ and its standard sqlite3 module.

```sh
python3 foundation/catalog.py
python3 foundation/catalog.py --show 096
python3 foundation/catalog.py --export /tmp/drem-foundation-v1
python3 foundation/test_catalog.py
```

The first command builds and verifies an in-memory database. Export writes catalog.sqlite and 110 Markdown briefs to a new directory. Choose another path for subsequent exports. No benchmark, training, model selection or random generation occurs. The old replay runner remains separate.

The two TSVs are curated background based on the journals and screening record through 94951a5. Historical entries link to recovered batch source, replay JSON and environment. One batch can cover several questions. A batch link does not establish a distinct implementation or pass for every ID. The audit and synthesis entries 051, 065 and 080 point to their written records. Original measurement limits in CONTINUITY.md and the journals apply.

Each Epoch V row identifies prior evidence, why the question remains open, specific preparation and a rejection condition. These are retrospective briefs for designing fresh protocols. The old protocols, seeds, model and first-pass timings are exposed. The briefs neither preregister new workloads nor authorize fresh validation on old holdouts.

Tables include iteration, prior, evidence, artifact and sample. The sample table contains selected columns of original CSVs. Round zero is cold. Families are scoped to iteration IDs. Use the source files for entropy, distinct counts and translation times. For example, inspect the prior evidence for 105 and paired rows for 110.

```sql
SELECT parent, topic, background FROM prior JOIN iteration ON parent=iteration.id
WHERE prior.id=105 ORDER BY parent;
SELECT family, round, mode, ns FROM sample WHERE id=110 AND round>0
ORDER BY family, round, mode;
```

sha256.json pins the inputs read by the tool, including the curated rows. Verification checks coverage, parent ordering, unique paired rounds, and byte identity against this local snapshot. It cannot authenticate provenance or establish scientific validity. The snapshot excludes private archives, changing journals and native build dependencies. See epoch5/validation.md for historical native revisions. Keep future campaigns in separate directories with versioned manifests. Never refresh this lock to hide drift.
