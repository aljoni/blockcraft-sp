# Two smooth solids on ARM7TDMI

[solids.c](solids.c) intersects a ray with a sphere or a circular ring torus. The torus is evaluated from its equation on the GBA, including its curved inner wall. There is no polygon approximation for either solid. The optical renderer decides what light follows the resulting path.

## What is stored

A centre and radius specify the sphere. The torus adds a symmetry axis, an outer parameter **R** measuring the distance to the tube centreline and a tube radius **r**. The outermost surface is at **R + r**. The supplied axis can be tilted. The normal at a torus hit points away from the nearest point on that centreline. The inner wall therefore has a normal pointing into the hole. A second ray starting in glass must find the first *exit*, even when another lobe lies further along the path.

All input vector components, radii and travel parameters are integers with 4,096 steps per scene unit (Q12). A hit returns the nearest representable positive parameter below the requested limit. Returning the limit means no accepted hit. The optical code may omit the normal when it only needs to know if something blocks a light. A ray intended to leave a surface must start a little way to the correct side. The solver cannot infer which side a point belongs to after rounding.

The numerical contract is specific to these scenes. The ray and symmetry directions must be within 0.5% of unit length. Each component of the relative origin must be within 32 scene units. Use positive distance limits up to 65,535 Q12 steps, sphere radii from 0.05 to 3, and rings with r at least 0.05, R − r at least 0.15 and R + r at most 2. These assumptions keep the early products, time indices and the later normal calculation in range. They exclude pinched and self-intersecting tori. The tests sample a narrower range described below. Geometry comes from the authored scenes. This internal interface performs no validation of arbitrary external input.

## A sphere, then a shorter search

For a ray starting at **v** relative to the centre with direction **d**, its closest approach on the infinite line occurs at

    m = −(v · d) / (d · d)
    p = v + m d
    w = sqrt(radius² − p · p) / |d|

If the square root has a negative argument the line misses. Otherwise the two intersections have parameters **m − w** and **m + w**. Evaluating the perpendicular vector directly protects small details when the camera is far away. The inverse length uses the first four terms of the expansion of (1 + e)⁻¹ᐟ² about e = 0, with e = d · d − 1. That compensates for small errors in a stored unit direction. An unrolled ARM integer square root keeps its remainder for rounding. A portable C version supports the independent host tests.

The same calculation clips a torus search to its enclosing sphere. A further test discards segments wholly above or below the tube. The bound is widened by two Q12 steps along the ray after a successful sphere intersection. Rounding in the initial bound can still matter near tangency.

## Four possible crossings

A ray can enter and leave the near lobe, cross the hole, then enter and leave the far lobe. Testing the signs at the beginning and the end alone could miss all four crossings. At point **p** relative to the centre, with unit axis **a**, form

    q = p · p − R² − r²
    h = 2R (p · a)
    F = q² + h² − (2Rr)²

F is negative in the glass and positive outside. Along the ray q is quadratic and h is linear, so F is a polynomial of degree four. The GBA represents F with five values (Bernstein coefficients). At every point in the search interval the value is a weighted mean of those five numbers. If all five are positive or all are negative we can skip the interval. This property is exact for the mathematical polynomial. Integer rounding places a limit on what we can infer about near-zero values.

To see where the numbers come from, let **P** and **T** be the clipped endpoints. In the quadratic representation of the pair (q,h), the three q controls are P · P, P · T and T · T, each reduced by R² + r². The three h controls are the two endpoint values with their average in the middle. Call the resulting pairs **L**, **M** and **H**. Write B(X,Y) for X · Y − (2Rr)². Multiplication of the quadratic curves then gives the following controls for 3F.

    3 B(L,L)
    3 B(L,M)
      B(L,H) + 2 B(M,M)
    3 B(M,H)
    3 B(H,H)

The scale of three avoids a division. To bisect this interval the processor takes successive averages of neighbours (de Casteljau subdivision). The leftmost results describe the nearer half and the rightmost results describe the farther half. The program follows the near half first, retaining the far half only if needed. At or below a quarter of a Q12 step it accepts a sign change and rounds the interval midpoint. Exact tangencies, extremely narrow pairs of roots and contacts closer than the travel resolution carry no guarantee.

## Precision and memory

The initial chord times retain 16 fraction bits. Local endpoint coordinates retain 20. Pair components keep 24, and their products use 64-bit temporaries. The five signed controls then fit into 32-bit words with room for adding neighbours. Concretely, if D bounds the endpoint lengths and R + r, the squared length of any pair is at most 4D⁴. For the middle pair write U = (P + T)/2, W = (P − T)/2. Then |U|² + |W|² ≤ D² and the squared length is bounded above by

    (|U|² − |W|² − R² − r²)² + 4R² |U|².

This convex expression in the two squared lengths reaches a maximum at a corner of that triangular region. Each corner gives at most 4D⁴. The subtracted cap is at most D⁴/4. Allowing a little extra for the widened chord, the controls for 3F fit below 2³⁰ in magnitude with 22 fraction bits at D near 2, or 24 bits for R + r below 5,900 Q12 steps. During subdivision, small controls are scaled up together by 256. Eleven extra time bits limit the drift of repeatedly rounded midpoints. The initial chord is at most 4.03 scene units long for the specified directions and ring sizes. At most 17 bisections reach the tolerance, so 17 fixed slots suffice for pending intervals. A capacity check also prevents writing past the array.

The optical lab link map measured **3,456 bytes** in internal RAM for these routines with Apple Clang 21.0.0 at `-O2` in ARM mode. Static compiler stack reports give 152 bytes in `torus` plus 532 in `firstRoot`, **684 bytes** along that call path, excluding the caller and any interrupt. Sphere plus chord uses 64 + 40 bytes. The routines require no heap or persistent data tables.

## Independent numerical checks

From the research tree, with the same build dependencies as the lab, run

```sh
python3 -IB lab/solids_test.py --count 20000 --san --arm --out build/solids-results.json
```

Omit `--arm` for the host-only comparison using Python 3.9 or later and Clang. The [recorded results](solids-results.json) used Python 3.9.6, Apple Clang 21.0.0 and mGBA 0.10.5. The host test enables undefined-behaviour and bounds traps. A separate test cartridge built with [solids_probe.c](solids_probe.c) contains input rays. It streams integer hit distances and normals through a rolling buffer. The harness checks every returned component against the C implementation. The test cartridge and its buffer are independent of the photographic cartridge and are removed after the run. No image data passes from a reference solver into the renderer.

The second comparison uses a different algorithm in double precision. It solves the sphere quadratic directly. For the torus it centres the ray at its closest approach, solves the cubic for the turning points of F, then bisects sign changes between those points using distance to the centreline. The same quantised inputs go to both algorithms. Travel roots too close to zero or the upper limit to round inside the interval are excluded. This measures errors after the input quantisation.

Each row below represents 20,000 rays per shape. Sphere radii vary from 0.06 to 2.9. Torus radii vary from 0.66 to 1.50 for R and 0.19 to 0.455 for r. Axes are randomly oriented with one in eight aligned to the z axis. The offset test starts 12 Q12 steps either side of an ideal surface with the ray pointing away from the interface. Tangency trials aim along the surface with an initial offset of up to five Q12 steps either side before rounding. They deliberately overrepresent silhouettes.

| Trial | Sphere hit/miss differences | Torus hit/miss differences | Worst paired travel error, sphere / torus, Q12 steps |
|---|---:|---:|---:|
| Exterior | 0 | 0 | 0.670 / 0.600 |
| Interior | 0 | 0 | 0.675 / 0.617 |
| Offset | 0 | 0 | 0.666 / 0.618 |
| Clipped | 0 | 0 | 0.658 / 0.601 |
| Near tangent | 3 | 2 | 3.892 / 1.884 |

**All 200,000 ARM distances and 600,000 normal components matched the host integer implementation exactly.** Against double precision there were four missed hits and one extra hit, all in the 40,000 deliberately near-tangent trials. The individual cases appear in the JSON. Across each group the 99th percentile direction error of the returned normals was below 0.05 degrees on paired hits. The largest distance from a reported hit to its mathematical surface was below 0.674 Q12 steps. These figures describe a repeatable sample, without implying that arbitrarily grazing paths are robust. Even a small angular error can alter a later internal reflection.

An earlier trial retained 16 local coordinate bits, rounded the sphere half-width to Q12 before further calculations and used fewer fraction bits during subdivision. On the separate 5,000-rays-per-group seed set it disagreed on 16 hit decisions in 50,000 trials. The current combination of changes reduced this to one on that same set. These were combined changes, so the improvement cannot be attributed to a single operation.

## Cost in the test cartridge

Two cascaded timers counted emulated processor cycles around each call, including dispatch and timer overhead. All hits requested normals. These measurements exclude scene selection, lighting, optical transport and framebuffer work. They apply to the mGBA test harness, without any physical-console timing claim.

| Exterior trial | Mean hit | Mean miss | 99th percentile hit | Worst hit across all trials |
|---|---:|---:|---:|---:|
| Sphere | 733 | 298 | 772 | 817 |
| Torus | 3,174 | 593 | 3,392 | 4,465 |

The torus costs most on paths which survive the bounds tests and need several subdivisions. A miss close to a silhouette costs more than a clear miss in open air. The separate cartridge hash, test stream hash, implementation hash and per-trial cycle summaries are in the results file.
