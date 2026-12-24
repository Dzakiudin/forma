"""Sizes of the hall, shared by build_gym.py and build_level.py. Centimetres."""
X0, X1, SIDE, TOP = -300.0, 5700.0, 2200.0, 760.0        # 60 x 44 m, 7.6 m high
SILL, HEAD = 450.0, 690.0                                  # the band of windows under the roof
ROOF = [300.0 + 900 * i for i in range(6)]                 # roof lights: start in x
ROOF_WIDE, ROOF_HALF = 200.0, 1750.0
BLOCK, BLOCK_Y, BLOCK_Z, COLS, ROWS = 34.0, -86.0, 50.0, 12, 9
FAN_COL, FAN_ROW, STEP = 8, 5, 614.0                       # one block window every STEP
WINDOWS = [STEP * k for k in range(-2, 4)]
