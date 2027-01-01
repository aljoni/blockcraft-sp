# The Fold and Veil · tracing a Klein bottle

The two studies share the same surface. **The Fold** gives it an opaque finish. **Veil** uses a translucent sheet so that the returning tube can be seen crossing the shoulder. The most important modelling decision comes before choosing a refractive index. Following one local side of this surface all the way round brings you back on the opposite side. A single global rule that labels one side as glass and the other as air would contradict itself.

## What is in the cartridge?

[The generator](klein.py) sweeps 48 points round each of 107 circular sections. The section centres climb the broad body, arch over a semicircle of radius 0.722, dive through the shoulder, widen and roll under the base. A point at section parameter `p` and angle `v` has coordinates

```
x = centre_x(p) + ax(p) cos(v)
y = centre_y(p) + ay(p) cos(v)
z = radius(p) sin(v)
```

Here `(ax,ay,0)` is the radius vector in the plane of the bend. The final section meets the first with the correspondence `v → π − v`, which reverses the order around the ring. This is the twisted identification of a Klein bottle. For the underlying construction, see [Christopher Walker's notes for John Baez's topology course, exercise 2](https://math.ucr.edu/home/baez/algebraic_topology/Math205B_Mar09.pdf#page=2). The profile, tessellation and spatial index are generated locally. There is no imported model, baked lighting, view-dependent depth map or photograph in the generator.

We join consecutive rings with pairs of triangles. Each logical edge has two incident triangles. The resulting mesh has 5,136 vertices, 15,408 edges and 10,272 triangles, giving an Euler characteristic of zero. The generator traverses the adjacency graph and attempts to make the order of vertices on every neighbouring face consistent. It reaches every face and encounters a contradiction, as required for this non-orientable surface. It also checks coincident seam positions with opposed local normals and rejects degenerate triangles.

Two patches at the crossing have independent identities. Their positions overlap in space and they never share an index there. A cross-section through `z=0` finds the returning tube cutting the body at about `(0.1921,1.5545)` and `(0.4562,1.3153)` in the triangulation. This is an immersed surface, as distinct from a bottle one could blow from a single sealed glass shell. These tests check the intended topology and examples of crossings. They do not classify every point of intersection.

## Voxel traversal as a spatial index

[The ARM kernel](klein.c) walks a 20 × 27 × 16 grid, with cells one eighth of a scene unit wide. Of the 8,640 cells, 2,138 contain references. The grid starts at `(−1.25,0,−1)`. During compilation each triangle adds its index to the cells touched by its bounding box, expanded by 4/4096 unit in every direction to tolerate rounding at cell boundaries. A cell can hold several independent sheets and much of its volume can be empty. The cells select candidates. Actual triangle intersections determine visibility.

| Data in ROM | Bytes before alignment |
| --- | ---: |
| 10,272 records at 36 bytes per triangle | 369,792 |
| 30,773 unsigned 16-bit indices | 61,546 |
| 8,641 unsigned 32-bit offsets | 34,564 |
| 4,101 reciprocal entries for boundary stepping | 16,404 |
| **Total** | **482,306** |

Duplicating the origin, two edge vectors and three sets of normal data per face keeps each candidate in one short contiguous record. There is no heap allocation or writable copy of the mesh. The busiest cell holds 55 entries. Testing a triangle twice in successive cells is possible. The extra work avoids keeping a per-ray visited array for over ten thousand faces.

Positions, distances, directions and normals use integers scaled by 4,096 (Q12). The kernel expects unit directions, checks components at most 4,100 counts in magnitude, accepts origins within ±24 units per coordinate and searches to a maximum of 48 units. It clips to the grid and follows the next crossing in increasing ray distance. A table of rounded reciprocals scaled by 2³⁰ avoids three general divisions. Each crossing is calculated afresh from the distance to that plane to limit cumulative drift. Ties use X, then Y, then Z. A triangle may extend through several cells. The traversal continues until it reaches the closest known hit or leaves the search interval.

The triangle test uses a two-sided form of the Möller–Trumbore construction. It checks signed determinants before dividing. For the compiled mesh the maximum conservative bound on the magnitude of the determinant is 1,046,992,400. The test suite also checks the bound on intermediate partial sums. Long products involving the origin use 64-bit arithmetic. A short integer quotient routine rounds the distance to the nearest Q12 count. A hit must have a positive rounded distance below the supplied limit. At equal rounded distances the first accepted face wins.

We calculate local surface directions from derivatives of the section, using a centred difference along the profile in its interior and one-sided differences at its ends. The kernel interpolates the vertex normals across each triangle, takes two normalisation steps and flips the result towards the arriving ray. Reflection works on either side. This smooths shading, while the silhouette and intersections still follow flat triangles. The transparent study assigns **zero geometric thickness**. Light can encounter successive sheets independently. There is no well-defined enclosed dielectric medium, wall thickness, path length through a wall or solid-glass transition at the crossing in this model. Close to a crossing, rounding or a secondary ray's origin offset can merge or skip distinct hits. A manufactured thick-walled object would require separate geometry and an explicit treatment of seams and intersections.

## Repeating the numerical checks

From the research checkout run `python3 -IB lab/klein_test.py` with Clang and Python 3. The normal cartridge build generates `build/klein.inc` with `python3 -IB lab/klein.py`. The test generates its own copy in a temporary directory. It compiles the unmodified intersection source on the host with undefined-behaviour and bounds checks enabled, a separate copy instrumented to count work, and a reference that ignores the grid. The reference intersects every face plane in double precision and tests inclusion on a two-dimensional projection selected by that face's strongest normal component. It uses the same quantised mesh. No pictures are calculated or passed to the cartridge by this test.

| Host numerical result | Observation |
| --- | ---: |
| Camera-like, internal, distant, axis, boundary and shared-vertex rays | 30,618 |
| Successful intersections | 15,828 |
| Hits with origins inside the grid | 6,788 |
| Mismatched rounded distances or misses | 0 |
| Maximum error in normal length | 0.956 Q12 count |
| Maximum normal-axis deviation on unique nearest hits | 0.0233° |
| Equal nearest distances after rounding, excluded from angular comparison | 1,373 |
| Grid cells visited, including empty cells | 314,007 |
| Candidate tests, including repeats | 877,356 |
| Peak candidate tests on one ray | 499 |
| Candidate tests for exhaustive traversal | 314,508,096 |

On these inputs the grid considered an average of 28.65 triangles per ray, about 0.279% of the exhaustive count. This measures candidate work. Clock time also depends on address calculation, memory access, clipping, interpolation, shading and the rays chosen by a particular photograph. Hardware timing cannot be inferred from that percentage.

As a separate estimate of surface approximation, the distance from each flat triangle's centroid to the ideal parametric point at the corresponding parameter centroid peaked at 0.00386931 scene units. This samples one location on each triangle. It gives neither a worst-case mathematical bound nor a comparison with a continuous analytic intersection solver. The ray test establishes agreement on the sampled inputs for this compiled mesh. Physical cartridge qualification remains separate.
