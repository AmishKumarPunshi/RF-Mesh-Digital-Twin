# Radio model

The equations approximate a link budget and smooth reception transition for study. Parameters are illustrative. No campus measurements, radio hardware or LoRa packet error curves were used.

## Signal path

For positions a and b in metres, d = √((ax − bx)² + (ay − by)²). For each axis-aligned building, clip the segment a + t(b − a), 0 ≤ t ≤ 1, to the open rectangle. For a nonparallel axis, order the two boundary parameters and intersect their interval with the current interval. A parallel axis must lie strictly inside its slab. Reject a segment whose bounding box misses the open interior. Require the clipped exit parameter to exceed the entry parameter. No fixed tolerance discards short crossings. If the second endpoint is indoors, clip from that end to preserve precision near the wall.

The interior length contributed by a surviving interval is d times its parameter length. Count one wall for each endpoint outside the open interior if a positive interior interval exists. A crossing from outdoors to outdoors costs two walls. An indoor-to-outdoor path costs one. Two points inside the same building contribute length and zero walls. A boundary endpoint going inward counts one wall there. Merely following the boundary or touching a corner contributes nothing. Coincident points have zero interior length and no walls. Sum walls Nw and interior metres db over buildings.

```text
L = L0 + 10 n log10(max(d,d0)/d0) + Nw Lw + α db + X
Pr(i,j) = Pt(i) + G(i) + G(j) − L
```

| Quantity | Default | Meaning |
|---|---:|---|
| Pt | 14 / 20 dBm | Pager / tower transmitter power |
| G | 0 / 3 dBi | Pager / tower gain, applied at both ends |
| d0 | 1 m | Reference and minimum distance in the logarithm |
| L0 | 40 dB | Loss at the reference distance before obstacles and shadowing |
| n | 2.7 | Dimensionless environmental exponent |
| Lw | 8 dB | Loss per crossed boundary |
| α | 0.3 dB/m | Interior loss per metre |
| σ | 3 dB | Stationary standard deviation of X |
| ρ | 0.95 | Correlation per graph refresh |
| Pthreshold | −90 dBm | Midpoint of reception transition |
| s | 4 dB | Positive sigmoid width |
| pmin | 0.05 | Inclusive viability cutoff |

For example, a clear 100 m pager link at zero shadowing has 40 + 27 × 2 = 94 dB loss and −80 dBm received power. Crossing two walls and 20 interior metres adds 22 dB. With the same gains and distance, received power falls to −102 dBm.

## Shadowing and reception

Initialize each unordered pair with X = σZ, where Z is a standard Gaussian draw. At each 100 ms graph update by default, use an independent innovation.

```text
Xnew = ρ Xold + σ √(1 − ρ²) Z
z = (Pr − Pthreshold) / s
p = 1 / (1 + exp(−z))
```

If Xold has variance σ², independence gives ρ²σ² + (1 − ρ²)σ² = σ². Positive X increases loss. Pair state persists below the routing cutoff. Both directions share X, distance and gain sum. Tower transmission adds 6 dB compared with a pager transmitting back to that tower. A tower can therefore reach a pager that cannot reach it.

For numerical stability the implementation evaluates q = exp(−|z|) and returns 1/(1+q) for z ≥ 0 or q/(1+q) otherwise. Both are bounded by 0 and 1. Only directions with p ≥ pmin enter the graph. At −90 dBm, p = 0.5. A seeded uniform draw below p at attempt start gives success. Acknowledgement is implicit.

## Delay and coverage

With independent constant-probability attempts, the expected number of transmissions is ETX = 1/p. The expected failures before success are (1−p)/p. Dijkstra sums w = tsuccess + ((1−p)/p) tfailure. At p = 0.5 and default 40 ms success and 100 ms timeout, w = 140 ms. Finite retries, changing links and waiting affect observed delivery times.

The heatmap evaluates H(x) = maxᵢ p(x,i) for a hypothetical transmitting pager and enabled receivers, before applying the graph cutoff. Shadowing is fixed at its zero mean. This is the best individual outgoing opportunity. It gives neither end-to-end reachability nor the probability that any receiver hears a broadcast. A 48 × 48 grid samples cell centres. The strongest received power also maximizes p, so candidates whose clear-path upper bound cannot improve the current best can be skipped. A red–yellow–green bitmap with adjustable opacity is scaled over the map. A new sample can start every 500 simulated ms during movement or after relevant control changes. The timer computes rows from one snapshot in short slices and displays only complete grids.

The model excludes reflections, diffraction, interference, collisions, traffic load, detailed MAC timing and distributed discovery. Relay towers decode and forward using the same TTL rules as pagers. They receive no explicit routing preference.
