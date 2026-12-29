"""Light and dark for a picture of one bit: the original draws a middle tone as a chequer. Here a
chequer is one flat tone, and a line keeps its edge."""


def tone(get, x, y):
    """0.0 dark to 1.0 light. get(x, y) is 0 or 1, or None for what is not in the picture."""
    c = get(x, y)
    near = [get(x - 1, y), get(x + 1, y), get(x, y - 1), get(x, y + 1)]
    far = [get(x - 1, y - 1), get(x + 1, y - 1), get(x - 1, y + 1), get(x + 1, y + 1)]
    near, far = [v for v in near if v is not None], [v for v in far if v is not None]
    n = sum(near) / len(near) if near else c
    f = sum(far) / len(far) if far else c
    flat = 0.25 * c + 0.5 * n + 0.25 * f
    if near and far and sum(v != c for v in near) >= len(near) - 1 and sum(v == c for v in far) >= len(far) - 1:
        return flat
    return 0.62 * c + 0.38 * flat


def hexes(text):
    """'310 520' to colours of three levels, 0 to 7 each."""
    return [tuple(int(v) for v in t) for t in text.split()]
