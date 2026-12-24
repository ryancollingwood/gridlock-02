"""Small tools for maps and masks: arrays with one entry per cell, indexed [x, z] or [x, z, y]."""
import numpy as np
from scipy import ndimage as ndi


def nearest(mask):
    """Index arrays that lead from every cell to the nearest one in the mask."""
    return tuple(ndi.distance_transform_edt(~mask, return_distances=False, return_indices=True))


def distance_to(mask):
    return ndi.distance_transform_edt(~mask)


def largest_part(mask):
    """The largest connected part of a mask."""
    labels, count = ndi.label(mask)
    if not count:
        return mask
    return labels == 1 + np.argmax(np.bincount(labels.ravel())[1:])


def grow(volume):
    """Adds the cells beside a volume. Does the same as ndi.binary_dilation, but much faster."""
    grown = volume.copy()
    grown[1:] |= volume[:-1]
    grown[:-1] |= volume[1:]
    grown[:, 1:] |= volume[:, :-1]
    grown[:, :-1] |= volume[:, 1:]
    grown[:, :, 1:] |= volume[:, :, :-1]
    grown[:, :, :-1] |= volume[:, :, 1:]
    return grown


def in_boxes(x, z, boxes):
    """Which of the places x, z lie inside any of the boxes, edges not included."""
    mask = np.zeros(np.broadcast(x, z).shape, bool)
    for box in boxes:
        mask |= (x > box.west) & (x < box.east) & (z > box.north) & (z < box.south)
    return mask


def in_polygon(x, z, corners):
    mask = np.zeros(np.broadcast(x, z).shape, bool)
    for (ax, az), (bx, bz) in edges(corners):
        if az != bz:
            mask ^= ((az > z) != (bz > z)) & (x < (bx - ax) * (z - az) / (bz - az) + ax)
    return mask


def in_hull(x, z, hull):
    """The same for a convex outline whose corners run as `clockwise` leaves them, edges included."""
    mask = np.ones(np.broadcast(x, z).shape, bool)
    for (ax, az), (bx, bz) in edges(hull):
        mask &= (bx - ax) * (z - az) - (bz - az) * (x - ax) <= 0
    return mask


def edges(corners):
    return zip(corners, corners[1:] + corners[:1])


def signed_area(corners):
    return sum(a[0] * b[1] - b[0] * a[1] for a, b in edges(corners)) / 2


def area(corners):
    return abs(signed_area(corners))


def clockwise(corners):
    return corners[::-1] if signed_area(corners) > 0 else corners


def highest(solid, empty):
    """Index of the highest filled cell of each column, or `empty`."""
    return np.where(solid.any(2), solid.shape[2] - 1 - np.argmax(solid[:, :, ::-1], 2), empty)
