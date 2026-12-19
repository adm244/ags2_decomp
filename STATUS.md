## Project status

Below is the table with completion status for each AGS version. Percentage value is calculated based on a number of functions (out of total) marked as **completed** at each stage.

Some versions are shipped with both DOS and Windows engines. These have separate completion status if not 100% complete (DOS on the left and Windows on the right).

This table is updated manually and represents current status of code in the repository which might be outdated. Reverse-engineering stage shows progress made in Ghidra and does **not** relate to state of the repository.

**RE** -- reverse-engineering stage (phase 1). \
**SR** -- source reconstruction stage (phase 2). \
**IM** -- instruction matching stage (phase 3).

| Version |  RE  |  SR  |  IM  |
|---------|------|------|------|
|  2.00   | 100% | 100% | 100% |
|  2.01   | 100% | 100% | 100% |
|  2.02   | 100% | 100% | 100% |
|  2.03   | 100% | 100% | 100% |
|  2.04   | 100% | 100% | 100% |
|  2.05   | 100% | 100% | 100% |
|  2.06   | 0/0% | 0/0% | 0/0% |
|  2.07   |  0%  |  0%  |  0%  |
|  2.10   | 0/0% | 0/0% | 0/0% |
|  2.11   | 0/0% | 0/0% | 0/0% |
|  2.12   | 0/0% | 0/0% | 0/0% |
|  2.14   | 0/0% | 0/0% | 0/0% |
|  2.15   | 0/0% | 0/0% | 0/0% |
|  2.20   | 0/0% | 0/0% | 0/0% |
|  2.21   | 0/0% | 0/0% | 0/0% |
|  2.22   | 0/0% | 0/0% | 0/0% |
|  2.30   | 0/0% | 0/0% | 0/0% |
|  2.31   | 0/0% | 0/0% | 0/0% |
|  2.40   | 0/0% | 0/0% | 0/0% |
|  2.50   | 0/0% | 0/0% | 0/0% |
|  2.51   | 0/0% | 0/0% | 0/0% |
|  2.52   | 0/0% | 0/0% | 0/0% |
|  2.54   | 0/0% | 0/0% | 0/0% |
|  2.55   | 0/0% | 0/0% | 0/0% |
|  2.56   | 0/0% | 0/0% | 0/0% |
|  2.61   | 0/0% | 0/0% | 0/0% |
|  2.62   | 0/0% | 0/0% | 0/0% |
|  2.70   |  0%  |  0%  |  0%  |
|  2.71   |  0%  |  0%  |  0%  |
|  2.72   |  0%  |  0%  |  0%  |

> 2.06, 2.07, 2.20 and 2.50 have a scaffolded directory in this fork: the
> original images are unpacked into `orig/`, function symbols were transferred
> from the previous version, and `src/` is still the 2.05 baseline. See each
> version README and `docs/research/` for the pending deltas.
