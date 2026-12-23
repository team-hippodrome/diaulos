# High-detail model test (2026-12-23)

Measures what dense models cost in a Diaulos battle, and draws a Wavefront .obj in place of one Pokemon. Test code only.

- This branch holds the diaulos side. Apply `libultraship.patch` inside `libultraship/` first: without it the test settings
  write past the renderer's 64 vertex slots. With no test setting on, nothing changes.
- Settings: the comment at the top of `src/port/test_model.cpp` (PORT_TEST_MODEL_*). `PORT_TEST_MODEL_DETAIL=1,2,3,4` cuts
  every model triangle into n * n, `PORT_TEST_NULL_DRAW=1` leaves out the graphics API, `PORT_TRACE_RENDER_TIMING=1` logs
  one `[detail]` line per picture.
- Runs: `run.sh <route> <out> K=V...` (PORT_SPEED=1 PORT_INTERPOLATE=1 for real-time frame rates), then `an.py <out>`.
  Discard list levels whose triangle count is not the full model's (scene loading).
- The model file is not included and must stay out of the repositories.
