# HYP-SCENE-002 Dimensional Passage

Enter Hypergeometry from World Lab with **H**, then press **B**. Press **E** to capture the mouse for walking. Use **[ / ]** to move W in 0.1 steps. Open the blue entrance with W above 0.30, walk into the middle room, then set W below −0.30 to open the amber exit. **B** returns to the pedestal chamber and **H** returns to World Lab.

The scene is defined as bounded affine solids in four coordinates. Each solid has an XYZ box, an active W interval, and a shear coefficient (k). A point belongs to that solid when ((x-kw,y,z,w)) belongs to the box product. Its section is an ordinary box with center (x_c+kw) for every W within its active interval. A solid ending at a W boundary stops contributing to the section when it is outside the slice. The blue and amber jambs shear in opposite directions. The shutters have overlapping W intervals so both apertures close near W=0. The renderer and walker see the same exact boxes.

A W change first checks the walker against each solid's swept box over the traversed interval. Within the clipped interval, the x extrema occur at its endpoints because the shear is linear. This gives the exact union per solid here. A blocked change preserves the old scene and shows a clearance message. Camera motion alone does not rebuild the scene. The W check assumes the user changes W while stationary for that input event. General rotation, curved solids and raymarched collision remain separate controls for future experiments.

Regression tests walk through both partitions with the appropriate W settings, verify that a closed partition and side geometry block walking, reject an unsafe W change in the aperture, and reject an out-of-range W. The standard scalar walker is the collision control. This is a correctness fixture. No latency or speed claim is inferred.

An X11 walkthrough at 640×480 entered Passage from the Hypergeometry Chamber, opened the blue aperture at W=0.60, crossed it, and opened the amber aperture at W=−0.60 before walking into the final room. The headless regression is available with `ctest -R '^hypergeometry_dimensional_passage$' --output-on-failure`.
