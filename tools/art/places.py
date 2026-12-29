"""Paints the ground of each stage: tiles of 16x16 pixels, and the sky behind them.

A stage is painted by rows of its map. Each tile has regions of one material, as boxes in the tile.
A material is five colours, dark to light. A region with the mode INK paints only what is light in
the original, and leaves the sky, or the hills, where it is dark.
"""
import shade
import shapes
from shade import hexes

ALL = 0, 0, 16, 16
INK = 'ink'


def z(material, *box):
    mode = None
    if box and isinstance(box[-1], str):
        mode, box = box[-1], box[:-1]
    return (material,) + (tuple(box) or ALL) + (mode,)


def each(numbers, *regions):
    return {n: list(regions) for n in numbers}


# --- the first stage -------------------------------------------------------------------------------

COMM = {
    'sky': '024 035 046 157 267 377 476 565 654 653',
    'mats': {
        'palm': '010 120 241 362 573', 'hill': '213 324 435 546 657', 'wall': '321 432 543 654 765', 'sand': '431 542 653 754 765',
        'tin': '122 233 455 566 677', 'plank': '310 421 532 643 754', 'glass': '012 134 256 467 677', 'brick': '300 411 522 633 743',
        'mast': '222 333 555 666 777', 'dark': '100 210 321 432 543', 'house': '211 322 433 544 655', 'roof': '300 510 621 732 743'},
    'tiles': {
        **each((50,), ), **each((5, 6), z('palm', INK)), **each((2, 3, 4), z('hill', 0, 0, 16, 16, 'edge')),
        **each((7,), z('wall', 0, 0, 16, 8), z('sand', 0, 8, 16, 16)), **each((0,), z('sand')),
        **each((8, 10), z('wall'), z('tin', 0, 0, 16, 9)), 9: [z('tin', 0, 0, 16, 8), z('dark', 0, 8, 16, 16)],
        8: [z('wall'), z('tin', 9, 0, 16, 8), z('plank', 8, 8, 16, 16)], 10: [z('wall'), z('tin', 0, 0, 7, 8), z('plank', 0, 8, 8, 16)],
        **each((11,), z('sand', 0, 0, 7, 16), z('plank', 8, 0, 16, 16)), **each((13, 15), z('sand'), z('plank', 0, 0, 8, 16)),
        12: [z('plank'), z('glass', 1, 4, 14, 14), z('roof', 0, 13, 16, 16)], 33: [z('plank')], 14: [z('plank')],
        16: [z('wall', 0, 0, 16, 8), z('sand', 0, 8, 16, 16), z('brick', 8, 0, 16, 16)], 17: [z('brick')], 18: [z('wall', 0, 0, 16, 8), z('sand', 0, 8, 16, 16), z('brick', 0, 0, 8, 16)],
        19: [z('hill', 0, 0, 16, 16, 'edge'), z('brick', 8, 7, 16, 16)], 20: [z('hill', 0, 0, 16, 7, 'edge'), z('brick', 0, 8, 16, 16)],
        21: [z('roof', 0, 0, 16, 5), z('glass', 0, 5, 16, 16)], 22: [z('hill', 0, 0, 16, 16, 'edge'), z('brick', 0, 8, 7, 16)],
        **each((23, 24), z('mast', INK)), **each((25, 26), z('hill', 0, 0, 16, 16, 'edge'), z('mast', 0, 0, 16, 16, 'line')),
        27: [z('wall', 0, 0, 16, 8), z('tin', 3, 0, 16, 8), z('sand', 0, 8, 16, 16), z('plank', 2, 9, 16, 16)],
        28: [z('tin', 0, 0, 16, 8), z('plank', 0, 8, 16, 16)], 31: [z('wall', 0, 0, 16, 8), z('tin', 0, 0, 5, 8), z('sand', 0, 8, 16, 16), z('plank', 0, 8, 14, 16)],
        29: [z('sand', 0, 0, 5, 16), z('plank', 3, 0, 16, 16), z('glass', 6, 1, 14, 6)], 30: [z('plank'), z('glass', 0, 1, 4, 6)],
        32: [z('sand', 12, 0, 16, 16), z('plank', 0, 0, 13, 16)],
        34: [z('house', 2, 1, 16, 16), z('roof', 0, 11, 16, 14)], **each((39, 42), z('house', 0, 1, 16, 16), z('roof', 0, 11, 16, 14)),
        45: [z('house', 0, 1, 9, 16), z('roof', 7, 10, 16, 13)], **each((35, 36, 37, 38), z('brick'), z('roof', 9, 0, 16, 16)),
        **each((40,), z('house'), z('glass', 5, 5, 16, 16)), **each((43,), z('house'), z('glass', 0, 5, 7, 16), z('glass', 12, 5, 16, 16)),
        41: [z('house'), z('glass', 5, 0, 16, 6)], 44: [z('house'), z('glass', 0, 0, 7, 6), z('glass', 12, 0, 16, 6)],
        **each((46,), z('hill', 8, 0, 16, 16, 'edge'), z('house', 0, 0, 10, 16)), **each((47, 48, 49), z('sand'), z('house', 0, 0, 10, 16)),
        47: [z('wall', 9, 0, 16, 8), z('sand', 9, 8, 16, 16), z('house', 0, 0, 9, 16)],
        1: [z('sand')], 51: [z('sand')]},
}

# --- the jungle ------------------------------------------------------------------------------------

JUNGLE = {
    'sky': '010 010 011 121 121 021 021 010 010 010',
    'mats': {
        'leaf': '010 120 131 252 473', 'far': '011 022 132 243 354', 'trunk': '100 210 421 632 753', 'palm': '020 130 351 562 773',
        'fern': '010 020 131 252 463', 'cave': '000 000 010 121 232', 'dusk': '002 013 124 246 467', 'bush': '010 021 141 262 473', 'grass': '020 031 141 252 463',
        'bloom': '020 130 251 543 755'},
    'tiles': {
        **each((11, 14, 17, 20), z('leaf')), **each((12, 15, 18, 21), z('leaf'), z('far', 0, 10, 16, 16)), **each((13, 16, 19, 22), z('cave'), z('far', 0, 10, 16, 16)),
        16: [z('cave'), z('trunk', 4, 0, 8, 16), z('trunk', 11, 0, 14, 16)], 22: [z('far'), z('cave', 0, 0, 16, 8)],
        **each((3, 4), z('fern')), **each((5, 6), z('dusk')), **each((7, 8), z('bush')), **each((1, 2), z('grass')), 47: [z('grass')], 48: [z('grass')],
        **each((49, 50), z('fern')),
        **each((23, 26, 30, 34), z('leaf')), **each((24, 27, 31, 35), z('leaf')), 27: [z('leaf'), z('trunk', 2, 6, 15, 16)], 31: [z('leaf'), z('trunk', 0, 9, 4, 16)],
        25: [z('cave')], 28: [z('trunk')], 29: [z('fern'), z('trunk', 2, 0, 15, 9)], 32: [z('trunk', 0, 0, 5, 16), z('leaf', 5, 0, 16, 16)], 33: [z('fern'), z('leaf', 3, 0, 16, 7)],
        36: [z('far'), z('cave', 0, 0, 16, 8)],
        37: [z('leaf'), z('palm', 5, 0, 16, 9)], 38: [z('palm')], 39: [z('palm')], 40: [z('palm', 0, 0, 16, 8), z('leaf', 0, 8, 16, 16)], 41: [z('leaf'), z('palm', 0, 0, 10, 8)],
        42: [z('palm', 0, 0, 16, 8), z('leaf', 0, 8, 16, 16)], 43: [z('palm', 0, 0, 16, 4), z('leaf', 0, 4, 16, 16), z('trunk', 2, 4, 13, 16)], 44: [z('leaf')],
        45: [z('cave'), z('trunk', 1, 0, 14, 16)], 46: [z('fern'), z('trunk', 1, 0, 14, 9)], 0: [z('grass')]},
}

# --- the village ----------------------------------------------------------------------------------

VILLAGE = {
    'sky': '212 323 424 534 634 743 752 762 763 764',
    'mats': {
        'peak': '212 323 434 545 667', 'wood': '011 021 131 242 363', 'bush': '010 120 231 352 563', 'dirt': '320 431 542 653 764',
        'straw': '210 420 531 642 763', 'post': '100 210 321 532 654', 'wall': '200 311 421 532 643', 'door': '000 100 100 211 322', 'weed': '120 231 342 553 664'},
    'tiles': {
        0: [z('peak', 0, 0, 16, 16, 'edge')], 1: [z('peak', 0, 0, 16, 16, 'edge')], **each((3, 4), z('peak', 0, 0, 16, 5), z('wood', 0, 5, 16, 16)), **each((5, 6), z('wood'), z('bush', 0, 8, 16, 16)),
        **each((7, 8), z('bush', 0, 0, 16, 8), z('weed', 0, 8, 16, 16)), 10: [z('dirt')], 10: [z('dirt')], 9: [z('dirt')],
        11: [z('peak', 0, 0, 16, 5), z('wood', 0, 5, 16, 16)], 12: [z('peak', 0, 0, 16, 5), z('wood', 0, 5, 16, 16), z('straw', 0, 6, 16, 16)],
        **each((13, 14), z('peak', 0, 0, 16, 5), z('straw', 0, 5, 16, 16)), 15: [z('peak', 0, 0, 16, 4), z('straw', 0, 4, 14, 16), z('wood', 14, 4, 16, 16)],
        16: [z('peak', 0, 0, 16, 5), z('wood', 0, 5, 16, 16)], 17: [z('wood'), z('straw', 13, 8, 16, 16)], **each((18, 19, 20), z('straw')), 21: [z('straw', 0, 0, 14, 9), z('post', 0, 9, 16, 16)],
        22: [z('wood'), z('post', 0, 9, 14, 16)], 23: [z('bush', 0, 0, 16, 8), z('weed', 0, 8, 16, 16), z('straw', 12, 0, 16, 9)], **each((24, 25, 26), z('straw', 0, 0, 16, 8), z('wall', 0, 8, 16, 16)),
        27: [z('door'), z('post', 0, 0, 3, 16)], 28: [z('wall', 0, 0, 12, 16), z('weed', 12, 8, 16, 16)], 29: [z('dirt'), z('post', 10, 0, 16, 16)], **each((30, 31, 32), z('wall'), z('post', 0, 2, 16, 5)),
        33: [z('door'), z('post', 12, 0, 16, 16)], 34: [z('wall', 0, 0, 12, 11), z('dirt', 0, 11, 16, 16)],
        35: [z('peak', 0, 0, 16, 5), z('wood', 0, 5, 16, 16)], 36: [z('peak', 0, 0, 16, 4), z('wood', 0, 4, 5, 16), z('straw', 4, 3, 16, 16)], **each((37, 38), z('peak', 0, 0, 16, 5), z('straw', 0, 5, 16, 16)),
        39: [z('peak', 0, 0, 16, 5), z('straw', 0, 5, 13, 16), z('wood', 13, 5, 16, 16)], 40: [z('wood'), z('bush', 0, 8, 16, 16)], 41: [z('wood', 0, 0, 5, 16), z('straw', 4, 0, 16, 16)],
        **each((42, 43), z('straw')), 44: [z('straw', 0, 0, 14, 14), z('wood', 14, 0, 16, 16)], 45: [z('wood'), z('straw', 0, 0, 6, 12)], 46: [z('bush', 0, 0, 16, 8), z('weed', 0, 8, 16, 16)],
        47: [z('door'), z('bush', 0, 0, 5, 8), z('weed', 0, 9, 9, 16)], **each((48, 49, 50), z('wall'), z('post', 0, 5, 16, 8)), 51: [z('bush', 6, 0, 16, 8), z('weed', 6, 8, 16, 16), z('wall', 0, 0, 7, 16)]},
}

# --- the powder magazine --------------------------------------------------------------------------

STORE = {
    'sky': '001 002 012 013 113 124 124 124 124 124',
    'mats': {
        'pine': '001 012 122 133 254', 'tree': '011 021 122 143 264', 'wire': '112 223 334 445 667', 'snow': '223 334 445 556 667', 'steel': '112 223 334 455 677',
        'roof': '122 233 344 566 777', 'dark': '000 001 111 222 443', 'wood': '110 211 321 432 654', 'door': '000 010 111 332 664', 'lamp': '220 430 650 762 775'},
    'tiles': {
        **each((0, 1), z('pine')), **each((2, 3), z('pine'), z('tree', 0, 7, 16, 16)), **each((4, 5), z('tree')), **each((6, 7), z('tree', 0, 0, 16, 5), z('wire', 0, 4, 16, 16)), **each((8, 9), z('wire')),
        11: [z('snow')], 11: [z('snow')], 10: [z('snow')],
        **each((12, 32), z('tree')), 13: [z('tree', 0, 0, 16, 5), z('roof', 0, 3, 16, 16)], 14: [z('tree', 0, 0, 16, 2), z('roof', 0, 1, 16, 16)], 15: [z('roof')], 16: [z('tree'), z('roof', 0, 4, 8, 16)],
        17: [z('roof', 12, 0, 16, 16), z('steel', 0, 0, 12, 16)], 33: [z('tree', 0, 0, 16, 5), z('wire', 0, 4, 8, 16), z('steel', 7, 4, 16, 16)], **each((18, 19), z('steel'), z('lamp', 0, 13, 16, 15)),
        20: [z('steel'), z('roof', 1, 5, 6, 16)], 21: [z('roof', 0, 0, 16, 5), z('dark', 0, 5, 16, 16)], 22: [z('steel'), z('dark', 8, 0, 16, 7)], 34: [z('wire', 0, 0, 5, 16), z('steel', 5, 0, 16, 16)],
        **each((23, 28), z('door')), **each((24, 29), z('door')), **each((25, 30), z('steel'), z('roof', 1, 0, 6, 16), z('door', 0, 0, 1, 16)), 26: [z('wire'), z('dark', 0, 0, 12, 16)],
        27: [z('steel')], 35: [z('snow'), z('steel', 0, 0, 16, 14)], 31: [z('snow'), z('dark', 0, 0, 12, 14)],
        36: [z('pine'), z('wood', 3, 4, 16, 16)], 37: [z('pine', 14, 0, 16, 16), z('wood', 0, 2, 14, 16)], 38: [z('tree'), z('wood', 4, 0, 16, 16)], 39: [z('tree', 14, 0, 16, 16), z('wood', 0, 0, 14, 16)],
        40: [z('tree'), z('wood', 4, 0, 16, 16)], 41: [z('dark', 0, 0, 14, 16), z('tree', 14, 0, 16, 16)], 42: [z('tree', 0, 0, 6, 5), z('wire', 0, 5, 6, 16), z('wood', 5, 0, 16, 16)], 43: [z('dark'), z('wire', 14, 5, 16, 16)],
        44: [z('wire', 0, 0, 6, 16), z('wood', 5, 0, 16, 16)], 45: [z('dark')], 46: [z('snow'), z('wood', 5, 0, 16, 9)], 47: [z('snow'), z('dark', 0, 0, 14, 8)],
        **each((48,), z('pine'), z('wood', 9, 0, 12, 16)), 49: [z('pine'), z('tree', 0, 7, 16, 16)], 50: [z('tree')], 51: [z('wire')]},
}

# --- the camp -------------------------------------------------------------------------------------

CAMP = {
    'sky': '001 012 023 124 235 346 456 556 655 654',
    'mats': {
        'peak': '223 334 445 556 667', 'tree': '010 121 232 343 564', 'brick': '200 311 421 532 643', 'dirt': '321 432 543 654 765',
        'tower': '321 432 543 654 765', 'roof': '122 233 455 566 677', 'plank': '210 321 432 543 654', 'glass': '012 134 256 467 677', 'post': '100 211 322 543 765', 'shade': '110 121 222 333 444'},
    'tiles': {
        **each((1, 5), z('peak', 0, 0, 16, 16, 'edge')), **each((2, 6), z('tree')), **each((3, 7), z('tree', 0, 0, 16, 5), z('brick', 0, 5, 16, 16)), 4: [z('brick')],
        10: [z('dirt')], 10: [z('dirt')], 9: [z('dirt')], 8: [z('dirt')],
        11: [z('peak', 0, 0, 16, 16, 'edge'), z('roof', 0, 3, 16, 8), z('post', 0, 7, 3, 16)], 12: [z('peak', 0, 0, 16, 16, 'edge'), z('roof', 0, 3, 14, 8), z('post', 0, 7, 2, 16)],
        13: [z('tree', 0, 0, 16, 8), z('tower', 0, 8, 16, 14), z('shade', 0, 12, 16, 16)], 14: [z('tree'), z('shade', 0, 8, 8, 16)], 15: [z('tower'), z('tree', 0, 0, 3, 5)], 16: [z('tower', 0, 0, 8, 16), z('brick', 9, 5, 16, 16), z('tree', 9, 0, 16, 5)],
        17: [z('tower')], 18: [z('tower', 0, 0, 9, 16), z('brick', 9, 0, 16, 16)], 19: [z('tower', 2, 0, 16, 8), z('dirt', 0, 8, 16, 16)], 20: [z('tower', 0, 0, 9, 8), z('dirt', 0, 8, 16, 16)],
        **each((21, 26), z('tree')), 21: [z('tree'), z('plank', 12, 9, 16, 16)], **each((22, 23, 24, 25), z('tree', 0, 0, 16, 7), z('roof', 0, 7, 16, 16)),
        27: [z('tree', 0, 0, 7, 5), z('brick', 0, 5, 7, 16), z('plank', 7, 0, 16, 16)], **each((28, 29, 30, 31), z('roof')), 32: [z('tree', 0, 0, 16, 5), z('brick', 3, 5, 16, 16), z('plank', 0, 0, 5, 16)],
        33: [z('brick', 0, 0, 6, 16), z('plank', 6, 0, 16, 16)], **each((34, 36), z('plank')), **each((35, 37), z('glass'), z('post', 0, 0, 16, 2), z('post', 0, 12, 16, 16)), 38: [z('brick', 9, 0, 16, 16), z('plank', 0, 0, 9, 16)],
        39: [z('dirt'), z('plank', 6, 0, 16, 10)], 40: [z('plank'), z('dirt', 0, 14, 16, 16)], **each((41, 43), z('plank'), z('glass', 0, 0, 16, 2), z('dirt', 0, 14, 16, 16)), 42: [z('plank'), z('dirt', 0, 14, 16, 16)],
        44: [z('dirt'), z('plank', 0, 0, 5, 14)], 45: [z('post'), z('peak', 0, 0, 16, 3)], 46: [z('plank')], 47: [z('plank')], 48: [z('post')], 49: [z('plank')], 50: [z('plank')], 51: [z('dirt')]},
}

# --- the airport ----------------------------------------------------------------------------------

AIRPORT = {
    'sky': '102 203 313 423 533 643 752 763 764 764',
    'mats': {
        'palm': '010 110 231 352 563', 'fence': '112 223 334 445 667', 'field': '110 221 331 442 653', 'road': '222 333 333 444 555', 'line': '333 444 554 665 776', 'plane': '122 234 345 456 677',
        'blade': '122 233 345 566 777', 'chop': '011 122 233 344 566', 'glass': '012 134 256 467 677', 'grass': '020 131 242 353 564', 'house': '311 422 533 654 776', 'roof': '300 410 510 721 743', 'black': '000 111 111 222 333'},
    'tiles': {
        6: [], **each((7, 8, 9), z('palm', INK)), 0: [z('fence', 0, 0, 16, 6), z('field', 0, 6, 16, 16)], 1: [z('field', 0, 0, 16, 8), z('road', 0, 8, 16, 16)], **each((4, 5), z('road', 0, 0, 16, 10), z('line', 0, 10, 16, 16)),
        2: [z('grass')], 3: [z('road'), z('line', 3, 4, 14, 7)],
        **each((10, 11), z('fence', 0, 0, 16, 6), z('field', 0, 6, 16, 16), z('blade', 0, 4, 16, 9)), 11: [z('fence', 0, 0, 16, 5), z('field', 0, 6, 16, 16), z('blade', 3, 3, 16, 8)],
        12: [z('blade', 0, 0, 16, 6), z('chop', 0, 6, 16, 16)], 13: [z('chop'), z('blade', 0, 0, 16, 5)], 14: [z('fence', 0, 0, 16, 5), z('field', 0, 6, 16, 16), z('blade', 0, 2, 12, 7), z('chop', 0, 7, 9, 16)],
        15: [z('fence', 0, 0, 16, 6), z('field', 0, 6, 16, 16), z('chop', 6, 5, 12, 16)], 16: [z('field', 0, 0, 16, 8), z('road', 0, 8, 16, 16), z('chop', 6, 0, 16, 9)],
        17: [z('chop'), z('roof', 0, 8, 16, 12), z('road', 0, 13, 16, 16)], 18: [z('chop'), z('glass', 8, 0, 16, 6), z('roof', 0, 8, 14, 12), z('road', 0, 13, 16, 16)], 19: [z('chop'), z('glass', 0, 0, 7, 8), z('road', 0, 13, 16, 16)],
        20: [z('field', 0, 0, 16, 8), z('road', 0, 8, 16, 16), z('chop', 0, 0, 14, 9)], **each((21, 22), z('plane', INK)),
        **each((23, 24, 25, 26, 27, 28), z('fence', 0, 0, 16, 6), z('plane', 0, 5, 16, 16)), 23: [z('fence', 0, 0, 16, 6), z('field', 0, 6, 16, 16), z('plane', 10, 9, 16, 16)], 28: [z('fence', 0, 0, 16, 6), z('plane', 0, 5, 13, 16), z('field', 12, 6, 16, 16)],
        29: [z('field', 0, 3, 16, 16), z('plane', 0, 0, 13, 8)], 30: [z('field', 0, 3, 16, 16), z('plane', 0, 0, 16, 4)],
        **each((31, 32, 33, 34, 35, 36), z('plane'), z('road', 0, 14, 16, 16)), **each((34, 35), z('black'), z('road', 0, 14, 16, 16)), 31: [z('plane'), z('road', 0, 12, 16, 16)], 36: [z('field', 9, 0, 16, 7), z('plane', 0, 0, 12, 10), z('road', 0, 9, 16, 16)],
        37: [z('field', 0, 0, 16, 7), z('road', 0, 7, 16, 16)],
        38: [z('roof', 0, 0, 16, 6), z('house', 0, 6, 16, 16)], 39: [z('palm', INK)], **each((40, 41, 43, 44), z('house'), z('roof', 0, 0, 16, 4)), 42: [z('house'), z('glass', 0, 0, 10, 7)], 45: [z('fence', 0, 0, 16, 6), z('field', 0, 6, 16, 16), z('house', 0, 5, 8, 16)],
        **each((46, 47, 48, 49, 50), z('house'), z('glass', 2, 6, 14, 14), z('roof', 0, 0, 16, 5)), 51: [z('field', 9, 0, 16, 8), z('road', 9, 8, 16, 16), z('house', 0, 0, 10, 14)]},
}

STAGES = {0: COMM, 1: JUNGLE, 3: VILLAGE, 4: STORE, 6: CAMP, 7: AIRPORT}
SKY = 1                     # its first index: 10 colours
MATS = 16                   # the first index of the first material


def palette(bank):
    s, out = STAGES[bank], [(0, 0, 0)] * 256
    for n, c in enumerate(hexes(s['sky'])):
        out[SKY + n] = c
    for k, text in enumerate(s['mats'].values()):
        for n, c in enumerate(hexes(text)):
            out[MATS + 5 * k + n] = c
    return out


def tile_rows(bank):
    """The row of the picture where each tile of the map is first."""
    where = {}
    for line, r in enumerate(shapes.ROWS[bank]):
        if isinstance(r, int):
            for c, t in enumerate(shapes.map_row(bank, r)):
                where.setdefault(t, (line, r, c))
    return where


def step(t):
    return 0 if t < 0.2 else 1 if t < 0.42 else 2 if t < 0.6 else 3 if t < 0.82 else 4


def paint_tile(bank, n, line, around):
    """16x16 indexes. `around` gives the pixels of the tiles beside it."""
    s = STAGES[bank]
    names = list(s['mats'])
    regions = s['tiles'].get(n)
    if regions is None:
        raise SystemExit('stage of bank %d: tile %s has no colours' % (bank, n))
    get = around
    top = []                        # where the hills begin in each column
    for x in range(16):
        first = [min([y for y in range(16) if get(x + d, y)] or [16]) for d in (-1, 0, 1)]
        top.append(min(first[1], max(first[0], first[2])))
    out = []
    for y in range(16):
        row = []
        for x in range(16):
            v = SKY + min(9, (line * 16 + y) // 5)
            for m, x0, y0, x1, y1, mode in regions:
                if not (x0 <= x < x1 and y0 <= y < y1):
                    continue
                if mode == 'edge' and y < top[x] or mode == 'line' and not get(x, y):
                    continue
                t = shade.tone(get, x, y)
                if mode == 'ink' and not get(x, y):
                    near = [get(x + d, y + e) for d in (-1, 0, 1) for e in (-1, 0, 1)]
                    if sum(near) >= 3:          # dark, between the lights of the thing
                        v = MATS + 5 * names.index(m) + (sum(near) > 4)
                    continue
                v = MATS + 5 * names.index(m) + (max(2, step(t)) if mode in ('ink', 'line') else step(t))
            row.append(v)
        out.append(row)
    return out


def paint(bank):
    """{number: 16x16 indexes} for all tiles that the stage shows."""
    out = {}
    lines = [i for i, v in enumerate(shapes.ROWS[bank]) if isinstance(v, int)]
    for n, (line, r, c) in sorted(tile_rows(bank).items()):
        def bit(x, y, c=c, line=line):
            rr, cc = line + (y >> 4), (c + (x >> 4)) & 255
            if rr not in lines:
                rr = line
            return shapes.tile(bank, shapes.map_row(bank, shapes.ROWS[bank][rr])[cc])[y & 15][x & 15]
        out[n] = paint_tile(bank, n, line, bit)
    for line, r in enumerate(shapes.ROWS[bank]):
        if isinstance(r, tuple) and r[0] == 'tile' and r[1] not in out:
            b = shapes.tile(bank, r[1])
            out[r[1]] = paint_tile(bank, r[1], line, lambda x, y: b[y & 15][x & 15])
    return out
