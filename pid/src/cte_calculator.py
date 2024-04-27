# Read from json file and calculate the CTE for each image

import json
from math import atan


# Calculate the CTE
def calculate_cte():
    with open("cones.json") as f:
        data = json.load(f)["cones"]
    cone1 = data[0]
    cone2 = data[1]
    slope = abs((cone2["y"] - cone1["y"]) / (cone2["x"] - cone1["x"]))
    cte = atan(slope)
    return cte
