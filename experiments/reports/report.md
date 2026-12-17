# Benchmark report

Source commit: `67d013f4d88f1f3bd1d681c471b70339a5f4a01a`; build: Release; seed: 12345; target repetitions: 10.
Run status: completed. Results are observations from one environment, not universal performance guarantees.
Environment: Linux / 6.6.87.2-microsoft-standard-WSL2; CPU: AMD Ryzen 5 7520U with Radeon Graphics; memory available at start: 3181368 kB; compiler: c++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0; timer: std::chrono::steady_clock.

## EXP-001 — IntVector growth

Observed 21 capacity transitions; last recorded capacity: 1048576. See growth.csv for the full trace.

## EXP-002 — Append and reservation

| algorithm | distribution | n | scenario | reservation | samples | median_ns_per_op | q1_ns_per_op | q3_ns_per_op | iqr_ns_per_op |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| intvector | random | 100 |  | reserved | 10 | 2.105 | 2.1 | 2.1775 | 0.07750000000000012 |
| intvector | random | 100 |  | unreserved | 10 | 16.785 | 13.502500000000001 | 24.3975 | 10.895 |
| intvector | random | 1000 |  | reserved | 10 | 1.934 | 1.92575 | 1.94075 | 0.014999999999999902 |
| intvector | random | 1000 |  | unreserved | 10 | 9.6585 | 8.8045 | 11.0015 | 2.196999999999999 |
| intvector | random | 10000 |  | reserved | 10 | 2.0926 | 2.038675 | 2.12035 | 0.08167500000000016 |
| intvector | random | 10000 |  | unreserved | 10 | 4.590450000000001 | 3.858025 | 5.19405 | 1.3360249999999998 |
| intvector | random | 100000 |  | reserved | 10 | 3.0693799999999998 | 2.936825 | 3.303155 | 0.36633000000000004 |
| intvector | random | 100000 |  | unreserved | 10 | 5.521345 | 3.92158 | 6.51 | 2.5884199999999997 |
| intvector | random | 1000000 |  | reserved | 10 | 2.085239 | 2.0518015 | 2.10768525 | 0.05588375000000001 |
| intvector | random | 1000000 |  | unreserved | 10 | 5.320123 | 3.6482605 | 7.6555315 | 4.007271 |
| std-vector | random | 100 |  | reserved | 10 | 0.9 | 0.8325 | 0.91 | 0.07750000000000001 |
| std-vector | random | 100 |  | unreserved | 10 | 7.865 | 7.359999999999999 | 13.4775 | 6.1175 |
| std-vector | random | 1000 |  | reserved | 10 | 0.441 | 0.441 | 0.526 | 0.08500000000000002 |
| std-vector | random | 1000 |  | unreserved | 10 | 7.54 | 6.964 | 8.241 | 1.2769999999999992 |
| std-vector | random | 10000 |  | reserved | 10 | 0.7829999999999999 | 0.724475 | 0.809325 | 0.08484999999999998 |
| std-vector | random | 10000 |  | unreserved | 10 | 1.91525 | 1.7275749999999999 | 2.753875 | 1.0263 |
| std-vector | random | 100000 |  | reserved | 10 | 2.7641850000000003 | 2.7186925 | 2.92943 | 0.21073750000000002 |
| std-vector | random | 100000 |  | unreserved | 10 | 3.79859 | 1.710705 | 4.9059525 | 3.1952475 |
| std-vector | random | 1000000 |  | reserved | 10 | 3.3657975 | 3.3273497499999998 | 3.39268225 | 0.06533250000000024 |
| std-vector | random | 1000000 |  | unreserved | 10 | 3.488717 | 2.60586625 | 4.97484975 | 2.3689834999999997 |

Reserved setup is outside timing. Capacity changes are observed proxies, not process-level allocation measurements.

## EXP-003 — Searches

| algorithm | distribution | n | scenario | reservation | samples | median_ns_per_op | q1_ns_per_op | q3_ns_per_op | iqr_ns_per_op |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| binary | random | 100 | hit |  | 10 | 7.9903564453125 | 7.8974609375 | 8.14019775390625 | 0.24273681640625 |
| binary | random | 100 | miss |  | 10 | 6.663330078125 | 6.513427734375 | 6.8643798828125 | 0.3509521484375 |
| binary | random | 1000 | hit |  | 10 | 12.244384765625 | 11.1551513671875 | 12.41912841796875 | 1.26397705078125 |
| binary | random | 1000 | miss |  | 10 | 10.2200927734375 | 9.5235595703125 | 10.72637939453125 | 1.20281982421875 |
| binary | random | 10000 | hit |  | 10 | 13.6678466796875 | 13.363525390625 | 14.01165771484375 | 0.64813232421875 |
| binary | random | 10000 | miss |  | 10 | 9.0079345703125 | 8.99462890625 | 9.0574951171875 | 0.0628662109375 |
| binary | random | 100000 | hit |  | 10 | 18.439208984375 | 16.513427734375 | 21.55987548828125 | 5.04644775390625 |
| binary | random | 100000 | miss |  | 10 | 12.0107421875 | 11.90228271484375 | 13.62188720703125 | 1.7196044921875 |
| binary | random | 1000000 | hit |  | 10 | 20.490234375 | 19.34552001953125 | 22.32379150390625 | 2.978271484375 |
| binary | random | 1000000 | miss |  | 10 | 13.31689453125 | 13.2833251953125 | 13.3763427734375 | 0.093017578125 |
| linear | random | 100 | hit |  | 10 | 25.958984375 | 25.60546875 | 26.0859375 | 0.48046875 |
| linear | random | 100 | miss |  | 10 | 32.123046875 | 32.09228515625 | 32.91064453125 | 0.818359375 |
| linear | random | 1000 | hit |  | 10 | 292.2099609375 | 277.53662109375 | 297.29248046875 | 19.755859375 |
| linear | random | 1000 | miss |  | 10 | 248.4521484375 | 247.962890625 | 249.68505859375 | 1.72216796875 |
| linear | random | 10000 | hit |  | 10 | 1155.6875 | 1142.2265625 | 1170.5078125 | 28.28125 |
| linear | random | 10000 | miss |  | 10 | 2358.182291666667 | 2356.752604166667 | 2369.71875 | 12.96614583333303 |
| linear | random | 100000 | hit |  | 10 | 16422.5625 | 15566.109375 | 19740.453125 | 4174.34375 |
| linear | random | 100000 | miss |  | 10 | 24185.8125 | 24080.9375 | 24876.984375 | 796.046875 |
| linear | random | 1000000 | hit |  | 10 | 228315.125 | 197208.765625 | 401594.53125 | 204385.765625 |
| linear | random | 1000000 | miss |  | 10 | 463162.90625 | 410019.5 | 707741.703125 | 297722.203125 |
| std-find | random | 100 | hit |  | 10 | 22.1728515625 | 22.1376953125 | 22.28466796875 | 0.14697265625 |
| std-find | random | 100 | miss |  | 10 | 19.333984375 | 19.16796875 | 19.333984375 | 0.166015625 |
| std-find | random | 1000 | hit |  | 10 | 252.052734375 | 176.65234375 | 287.4296875 | 110.77734375 |
| std-find | random | 1000 | miss |  | 10 | 184.63671875 | 183.79541015625 | 184.79833984375 | 1.0029296875 |

Showing 24 of 40 matching groups; see the full summary CSV.

All four search the same sorted sequence; preprocessing is excluded. Batch sizes differ, which can affect cache warming and isolated-query interpretation.

## EXP-004 — Sorting scalability

| algorithm | distribution | n | scenario | reservation | samples | median_ns_per_op | q1_ns_per_op | q3_ns_per_op | iqr_ns_per_op |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| insertion | random | 100 |  |  | 10 | 2099.0 | 1964.0 | 2279.25 | 315.25 |
| insertion | random | 1000 |  |  | 10 | 127252.5 | 116797.25 | 146515.5 | 29718.25 |
| insertion | random | 10000 |  |  | 10 | 11115514.5 | 10650113.0 | 11472399.25 | 822286.25 |
| merge | random | 100 |  |  | 10 | 5456.0 | 5230.75 | 6538.0 | 1307.25 |
| merge | random | 1000 |  |  | 10 | 59235.0 | 52404.0 | 62779.5 | 10375.5 |
| merge | random | 10000 |  |  | 10 | 607572.5 | 591466.75 | 652024.75 | 60558.0 |
| merge | random | 100000 |  |  | 10 | 8341900.0 | 8326738.0 | 8599643.0 | 272905.0 |
| merge | random | 1000000 |  |  | 10 | 95784520.0 | 90309870.25 | 114457181.25 | 24147311.0 |
| quick | random | 100 |  |  | 10 | 3497.0 | 3083.75 | 4228.0 | 1144.25 |
| quick | random | 1000 |  |  | 10 | 56450.5 | 48900.5 | 58649.75 | 9749.25 |
| quick | random | 10000 |  |  | 10 | 580761.0 | 566485.0 | 592733.25 | 26248.25 |
| quick | random | 100000 |  |  | 10 | 7843981.0 | 7630993.25 | 8456222.0 | 825228.75 |
| quick | random | 1000000 |  |  | 10 | 80090385.5 | 79369650.75 | 94787661.25 | 15418010.5 |
| std-sort | random | 100 |  |  | 10 | 1258.0 | 1199.5 | 1532.75 | 333.25 |
| std-sort | random | 1000 |  |  | 10 | 34512.0 | 32809.0 | 36078.25 | 3269.25 |
| std-sort | random | 10000 |  |  | 10 | 414933.0 | 391221.5 | 464504.75 | 73283.25 |
| std-sort | random | 100000 |  |  | 10 | 5420197.0 | 5097599.25 | 6030282.5 | 932683.25 |
| std-sort | random | 1000000 |  |  | 10 | 62023896.5 | 59196719.0 | 84524410.5 | 25327691.5 |


## EXP-005 — Distribution sensitivity

| algorithm | distribution | n | scenario | reservation | samples | median_ns_per_op | q1_ns_per_op | q3_ns_per_op | iqr_ns_per_op |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| insertion | duplicates | 1000 |  |  | 10 | 106427.0 | 106114.25 | 107030.5 | 916.25 |
| insertion | equal | 1000 |  |  | 10 | 1077.0 | 1062.0 | 1162.0 | 100.0 |
| insertion | nearly | 1000 |  |  | 10 | 3962.5 | 3742.0 | 4110.5 | 368.5 |
| insertion | random | 1000 |  |  | 10 | 127252.5 | 116797.25 | 146515.5 | 29718.25 |
| insertion | reverse | 1000 |  |  | 10 | 213981.5 | 213215.0 | 228567.75 | 15352.75 |
| insertion | sorted | 1000 |  |  | 10 | 1243.0 | 1157.25 | 1383.0 | 225.75 |
| merge | duplicates | 1000 |  |  | 10 | 41806.5 | 41250.75 | 42595.5 | 1344.75 |
| merge | equal | 1000 |  |  | 10 | 15605.5 | 15067.25 | 16364.5 | 1297.25 |
| merge | nearly | 1000 |  |  | 10 | 18806.5 | 18346.0 | 19157.75 | 811.75 |
| merge | random | 1000 |  |  | 10 | 59235.0 | 52404.0 | 62779.5 | 10375.5 |
| merge | reverse | 1000 |  |  | 10 | 17083.0 | 16477.0 | 18631.5 | 2154.5 |
| merge | sorted | 1000 |  |  | 10 | 17033.0 | 16592.0 | 19129.5 | 2537.5 |
| quick | duplicates | 1000 |  |  | 10 | 15059.5 | 14793.25 | 17048.25 | 2255.0 |
| quick | equal | 1000 |  |  | 10 | 937.0 | 861.0 | 989.5 | 128.5 |
| quick | nearly | 1000 |  |  | 10 | 26261.0 | 25028.5 | 28064.5 | 3036.0 |
| quick | random | 1000 |  |  | 10 | 56450.5 | 48900.5 | 58649.75 | 9749.25 |
| quick | reverse | 1000 |  |  | 10 | 23506.5 | 22989.25 | 24675.25 | 1686.0 |
| quick | sorted | 1000 |  |  | 10 | 28656.0 | 28362.75 | 29232.0 | 869.25 |


## EXP-006 — Standard-library baselines

| algorithm | distribution | n | scenario | reservation | samples | median_ns_per_op | q1_ns_per_op | q3_ns_per_op | iqr_ns_per_op |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| std-find | random | 100 | hit |  | 10 | 22.1728515625 | 22.1376953125 | 22.28466796875 | 0.14697265625 |
| std-find | random | 100 | miss |  | 10 | 19.333984375 | 19.16796875 | 19.333984375 | 0.166015625 |
| std-find | random | 1000 | hit |  | 10 | 252.052734375 | 176.65234375 | 287.4296875 | 110.77734375 |
| std-find | random | 1000 | miss |  | 10 | 184.63671875 | 183.79541015625 | 184.79833984375 | 1.0029296875 |
| std-find | random | 10000 | hit |  | 10 | 867.7291666666667 | 862.5364583333333 | 876.5755208333334 | 14.039062500000114 |
| std-find | random | 10000 | miss |  | 10 | 1784.2552083333335 | 1765.6510416666667 | 1840.8776041666665 | 75.22656249999977 |
| std-find | random | 100000 | hit |  | 10 | 11841.5 | 11574.078125 | 12307.21875 | 733.140625 |
| std-find | random | 100000 | miss |  | 10 | 17933.65625 | 17916.28125 | 18099.28125 | 183.0 |
| std-find | random | 1000000 | hit |  | 10 | 212304.5625 | 135304.21875 | 308746.109375 | 173441.890625 |
| std-find | random | 1000000 | miss |  | 10 | 480815.125 | 461001.046875 | 494654.203125 | 33653.15625 |
| std-lower-bound | random | 100 | hit |  | 10 | 7.636962890625 | 7.58319091796875 | 7.7196044921875 | 0.13641357421875 |
| std-lower-bound | random | 100 | miss |  | 10 | 12.8643798828125 | 9.9173583984375 | 13.24603271484375 | 3.32867431640625 |
| std-lower-bound | random | 1000 | hit |  | 10 | 12.1783447265625 | 11.200439453125 | 13.275390625 | 2.074951171875 |
| std-lower-bound | random | 1000 | miss |  | 10 | 14.52294921875 | 14.39764404296875 | 14.5699462890625 | 0.17230224609375 |
| std-lower-bound | random | 10000 | hit |  | 10 | 13.4393310546875 | 13.3592529296875 | 14.79803466796875 | 1.43878173828125 |
| std-lower-bound | random | 10000 | miss |  | 10 | 9.296630859375 | 9.269775390625 | 9.37054443359375 | 0.10076904296875 |
| std-lower-bound | random | 100000 | hit |  | 10 | 18.674072265625 | 17.187255859375 | 23.74359130859375 | 6.55633544921875 |
| std-lower-bound | random | 100000 | miss |  | 10 | 11.701171875 | 11.63446044921875 | 11.7139892578125 | 0.07952880859375 |
| std-lower-bound | random | 1000000 | hit |  | 10 | 20.8486328125 | 19.996826171875 | 23.068115234375 | 3.0712890625 |
| std-lower-bound | random | 1000000 | miss |  | 10 | 25.89013671875 | 21.9970703125 | 30.59246826171875 | 8.59539794921875 |
| std-sort | random | 100 |  |  | 10 | 1258.0 | 1199.5 | 1532.75 | 333.25 |
| std-sort | random | 1000 |  |  | 10 | 34512.0 | 32809.0 | 36078.25 | 3269.25 |
| std-sort | random | 10000 |  |  | 10 | 414933.0 | 391221.5 | 464504.75 | 73283.25 |
| std-sort | random | 100000 |  |  | 10 | 5420197.0 | 5097599.25 | 6030282.5 | 932683.25 |

Showing 24 of 35 matching groups; see the full summary CSV.


## EXP-007 — Operation counts

| algorithm | distribution | n | scenario | samples | median_comparisons | median_writes |
| --- | --- | --- | --- | --- | --- | --- |
| binary | duplicates | 100 | hit | 10 | 7.625 |  |
| binary | duplicates | 100 | miss | 10 | 8.0 |  |
| binary | duplicates | 1000 | hit | 10 | 11.0 |  |
| binary | duplicates | 1000 | miss | 10 | 11.0 |  |
| binary | duplicates | 10000 | hit | 10 | 14.125 |  |
| binary | duplicates | 10000 | miss | 10 | 15.0 |  |
| binary | duplicates | 100000 | hit | 10 | 17.8125 |  |
| binary | duplicates | 100000 | miss | 10 | 18.0 |  |
| binary | duplicates | 1000000 | hit | 10 | 20.625 |  |
| binary | duplicates | 1000000 | miss | 10 | 21.0 |  |
| binary | equal | 100 | hit | 10 | 8.0 |  |
| binary | equal | 100 | miss | 10 | 8.0 |  |
| binary | equal | 1000 | hit | 10 | 11.0 |  |
| binary | equal | 1000 | miss | 10 | 11.0 |  |
| binary | equal | 10000 | hit | 10 | 15.0 |  |
| binary | equal | 10000 | miss | 10 | 15.0 |  |
| binary | equal | 100000 | hit | 10 | 18.0 |  |
| binary | equal | 100000 | miss | 10 | 18.0 |  |
| binary | equal | 1000000 | hit | 10 | 21.0 |  |
| binary | equal | 1000000 | miss | 10 | 21.0 |  |
| binary | nearly | 100 | hit | 10 | 7.6875 |  |
| binary | nearly | 100 | miss | 10 | 8.0 |  |
| binary | nearly | 1000 | hit | 10 | 11.0 |  |
| binary | nearly | 1000 | miss | 10 | 11.0 |  |

Showing 24 of 198 matching groups; see the full summary CSV.

Counters come from separate untimed runs; unavailable fields remain blank.

## EXP-008 — Storage and recursion

| algorithm | distribution | n | reservation | samples | median_max_recursion_depth | median_final_capacity |
| --- | --- | --- | --- | --- | --- | --- |
| intvector | duplicates | 100 | reserved | 10 |  | 100.0 |
| intvector | duplicates | 100 | unreserved | 10 |  | 128.0 |
| intvector | duplicates | 1000 | reserved | 10 |  | 1000.0 |
| intvector | duplicates | 1000 | unreserved | 10 |  | 1024.0 |
| intvector | duplicates | 10000 | reserved | 10 |  | 10000.0 |
| intvector | duplicates | 10000 | unreserved | 10 |  | 16384.0 |
| intvector | duplicates | 100000 | reserved | 10 |  | 100000.0 |
| intvector | duplicates | 100000 | unreserved | 10 |  | 131072.0 |
| intvector | duplicates | 1000000 | reserved | 10 |  | 1000000.0 |
| intvector | duplicates | 1000000 | unreserved | 10 |  | 1048576.0 |
| intvector | equal | 100 | reserved | 10 |  | 100.0 |
| intvector | equal | 100 | unreserved | 10 |  | 128.0 |
| intvector | equal | 1000 | reserved | 10 |  | 1000.0 |
| intvector | equal | 1000 | unreserved | 10 |  | 1024.0 |
| intvector | equal | 10000 | reserved | 10 |  | 10000.0 |
| intvector | equal | 10000 | unreserved | 10 |  | 16384.0 |
| intvector | equal | 100000 | reserved | 10 |  | 100000.0 |
| intvector | equal | 100000 | unreserved | 10 |  | 131072.0 |
| intvector | equal | 1000000 | reserved | 10 |  | 1000000.0 |
| intvector | equal | 1000000 | unreserved | 10 |  | 1048576.0 |
| intvector | nearly | 100 | reserved | 10 |  | 100.0 |
| intvector | nearly | 100 | unreserved | 10 |  | 128.0 |
| intvector | nearly | 1000 | reserved | 10 |  | 1000.0 |
| intvector | nearly | 1000 | unreserved | 10 |  | 1024.0 |

Showing 24 of 180 matching groups; see the full summary CSV.

Depth and capacities are observed counters. Auxiliary memory bounds are analytical; process-level memory consumption was not measured.

Skipped, failed and invalid samples are excluded from statistics and are counted in the summary. Percentiles use linear interpolation. See ADR-004 for workload definitions, timing boundaries and limitations.
