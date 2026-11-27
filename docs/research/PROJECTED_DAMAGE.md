# GFX-003 · Geometry-derived chamber invalidation

**Hypothesis.** For a fixed camera and light, projecting the previous and current oriented bounds of moving boxes can avoid enough output copies to beat full copying. Camera and lighting changes should use full-image damage until their dependencies are modeled.

Conservative projected bounds and dirty rectangles are established techniques. The candidate is validated against DRE's [GFX-002 exact image oracle](CHAMBER_DAMAGE.md). The control is a full copy of the same reference render into an independent output buffer.

## Method

For the same immutable scene, identical relevant render states predict no damage. A changed camera or moving light predicts full damage. Otherwise a changed animation angle projects the eight corners of each animated box at both endpoints, using the same camera basis and box rotation as rasterization. When every corner is in front of the near plane, perspective extrema of a convex box occur at its vertices. The projected envelope contains visible fragments after frustum clipping. One pixel of padding covers reference rasterizer subpixel snap and floating-point roundoff. Bounds are clamped to the output and expanded to tile boundaries. The implementation returns a single enclosing tile rectangle, so it can copy extra tiles between objects or along rotated silhouettes.

Boxes entirely behind the near plane, beyond the far plane or off-screen can predict no damage. A box crossing the near plane conservatively falls back to full damage. The candidate assumes the renderer's current local, flat-shaded surfaces without shadows, reflections, or any screen-space post-processing. Changing static geometry, resizing, using a new renderer, or adding dependencies requires full invalidation or a separate proof.

The benchmark times reference rendering, full copy, exact scan and tile copy, prediction, and predicted copy in separate brackets. It rotates the order of the three output-update paths. All use the same freshly rendered frame. Dirty prediction computes a single rectangle with constant scratch space and a scene-box scan on changed angles, while copying uses contiguous spans of rows. Full fallback uses a contiguous image copy. Scene sampling, allocation, validation, checksums and serialization stay outside the timing window. The harness allocates a third output buffer for the candidate. It asserts zero missed oracle tiles and exact output equality for every transition. The optional trace adds predicted tiles, extra tiles, prediction time and predicted-copy time. Per-frame totals are accumulated before taking percentiles.

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --predict-damage \
  --frames 480 --warmup 10 --damage-trace /tmp/cube-prediction.csv
```

The renderer still generates each frame in full. Successful prediction validates an output update region for this fixture. It does not measure a region-limited renderer. See the [reference-machine report](results/GFX-003-M520.md).
