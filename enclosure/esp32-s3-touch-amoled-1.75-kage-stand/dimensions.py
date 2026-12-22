"""Dimensions in mm. Positive Y points from the viewer towards the ninja."""

from math import radians

# Outer radius, half-depth, edge relief for the pocket. C has a rounded rim.
CASES = {"1.75C": (27.50, 7.525, 3.4), "1.75-B": (25.50, 6.05, 0.6)}
CENTER = (0, -42.5, 54.0)
LEAN = radians(10)
GRIP = radians(33)  # from six o'clock
RADIAL = 0.25
AXIAL = 0.4
