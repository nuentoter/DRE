# Saint Alder County • Concept atlas 01

[Game 07 handoff](../07-for-the-love-of-the-wheel.md) · [County sheet](county.svg) · [Road coordinates](roads.json)

![County road plan](county.svg)

## How the county fits together

This fictional northern Maine and Canadian border setting compresses a mountain watershed, farm belt and working port into one playable county. The suggested 16 × 9.6 km footprint is a starting hypothesis. Use the same proportions at a different scale if driving tests call for it. Numbering follows the original district list. Red dots mark the E hubs. On local sheets, A through E refer to the five places in that district.

| Field notes | Sheet | Character |
|---|---|---|
| [01 · Birch Falls](01-birch-falls.md) | [Map](01-birch-falls.svg) | A garage with a view of the falls |
| [02 · Port Mercer](02-port-mercer.md) | [Map](02-port-mercer.svg) | The county’s working waterfront |
| [03 · Blackpine Mountains](03-blackpine-mountains.md) | [Map](03-blackpine-mountains.svg) | A loaded descent through the spruce |
| [04 · Saint Alder City](04-saint-alder-city.md) | [Map](04-saint-alder-city.svg) | Streetlights around the viaduct |
| [05 · The Barrens](05-the-barrens.md) | [Map](05-the-barrens.svg) | Where the road loses its edges |
| [06 · Old Mill District](06-old-mill-district.md) | [Map](06-old-mill-district.svg) | The second life of a paper mill |
| [07 · North Country](07-north-country.md) | [Map](07-north-country.svg) | Potato fields to the horizon |
| [08 · Crown Highway](08-crown-highway.md) | [Map](08-crown-highway.svg) | The long road between jobs |
| [09 · Devil’s Quarry](09-devils-quarry.md) | [Map](09-devils-quarry.svg) | A spiral of pale stone |
| [10 · Moosehead Lake](10-moosehead-lake.md) | [Map](10-moosehead-lake.svg) | Two shores and a winter shortcut |
| [11 · The Borderlands](11-the-borderlands.md) | [Map](11-the-borderlands.svg) | The last lit window |
| [12 · Rustwood](12-rustwood.md) | [Map](12-rustwood.svg) | Engines under the floorboards |

## Routes worth testing

- **First paycheck** — 01A garage → 01B post office → 01C school → 01D dairy → 01E store → 01A garage. Compare C–D on the muddy trail with C–E–D on pavement. Passing the store before the dairy must not complete an out-of-order stop.
- **Timber run** — Blackpine A–E–D → Quarry B–E–A–E–D → Barrens B–E–C → City A–E–B → Birch Falls D. Use the mountains for braking, the wetland for traction and the city for trailer clearance.
- **Night freight** — Port B → Rustwood D–E–A → Crown C–E–A → Birch C. Compare the loaded run with a timed car run over the same sectors. Turn north at the diner on a repeat to defeat a straight-line prefetch assumption.
- **Winter circuit** — Birch B → Lake D–A, cross to C on the event ice, then head east to the mill. When the crossing closes, compare A–B–C and A–E–C. Always provide a recovery landing.

## Building from these sheets

Run `python3 build.py` here with Python 3.9+ and no external packages. Edit the geometry and surface tables in [build.py](build.py), the five lines per district in [regions.txt](regions.txt), and this overview in [guide.txt](guide.txt). Regenerate and commit the SVG, Markdown and JSON together. Keep IDs stable when adjusting geometry. The script validates matching gate positions, endpoint references and connectivity with and without trails and winter ice.

Each planning cell is 4,000 × 3,200 m. World origin is the northwest corner. East increases X and south increases Y. Subtract a district's nw_m for local coordinates. Each roads.json edge stores [from, to, surface, polyline in world metres]. Edges are bidirectional. G01-10 means the shared gate between 01 and 10. Surface codes are h Crown highway, p pavement, g gravel, t trail and w winter event. The dashed blue legend samples the white dashed ice link over water. Only named nodes connect roads. Intermediate bends and incidental line crossings do not create turns.

Treat gates as continuous seams, not loading screens. The grid is an authoring aid. Derive runtime streaming chunks from measurements. Trees, water, fields, buildings and contours are illustrative. Before importing a route, survey elevations, smooth tight curves, specify widths, check sightlines, mark bridges and culverts, and test collision and trailer clearance. No terrain mesh, traffic lanes, physics, seasonal logic or playable level is included.

Build the Birch Falls loop first after vehicle handling is verified. Try the hatchback and moped on both routes, then a pickup in rain. Record driving time, missed turns, camera clipping and whether the shortcut changes vehicle choice. Scale the county only after testing. For DRE, compare fixed views with moving routes on the target laptop, especially Crown Highway at speed.
