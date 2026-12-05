# HYP-SCENE-002 Dimensional Passage

Choose **Dimensional Passage** in the normal room list or select it at the Destination screen on World Lab’s console. From a fresh Lab, click the **previous room** arrow once. The far wall opens onto Passage. Walk through with the mouse already captured. The arrival slice is W=+0.60, so the blue entrance is open. Walk into the middle room, then use **[** to move W below −0.30 and open the amber exit. **H** returns to World Lab.

The scene is defined as bounded affine solids in four coordinates. Each solid has an XYZ box, an active W interval, and a shear coefficient (k). A point belongs to that solid when ((x-kw,y,z,w)) belongs to the box product. Its section is an ordinary box with center (x_c+kw) for every W within its active interval. A solid ending at a W boundary stops contributing to the section when it is outside the slice. The blue and amber jambs shear in opposite directions. The shutters have overlapping W intervals so both apertures close near W=0. The renderer and walker see the same exact boxes.

A W change first checks the walker against each solid's swept box over the traversed interval. Within the clipped interval, the x extrema occur at its endpoints because the shear is linear. This gives the exact union per solid here. A blocked change preserves the old scene and shows a clearance message. Camera motion alone does not rebuild the scene. The W check assumes the user changes W while stationary for that input event. General rotation, curved solids and raymarched collision remain separate controls for future experiments.

Regression tests walk through both partitions with the appropriate W settings, verify that a closed partition and side geometry block walking, reject an unsafe W change in the aperture, and reject an out-of-range W. The standard scalar walker is the collision control. This is a correctness fixture. No latency or speed claim is inferred.

An X11 walkthrough at 640×480 entered Passage from the Hypergeometry Chamber, opened the blue aperture at W=0.60, crossed it, and opened the amber aperture at W=−0.60 before walking into the final room. The headless regression is available with `ctest -R '^hypergeometry_dimensional_passage$' --output-on-failure`.

The interactive W path reuses the scene’s box storage and a separate sweep buffer. The far-wall preview is rebuilt on destination or relief changes. Console and experiment readout updates replace a separate surface suffix and retain the preview. The renderer now also [retains the lab backdrop across readout edits](chamber/LAB_READOUT.md).

Direct-entry validation at 640×480 used only the physical previous-room button and walking to enter Passage. The World Lab view showed the blue partition through the far wall before crossing, and the arrival HUD showed the same W=+0.60 slice with mouse look already captured.
