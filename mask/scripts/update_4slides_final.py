import json
import subprocess

PRES_ID = "1O94uW-vBvuHa8OT9kHIwsFPPgONwTVK4qkO6yQeTqwg"

# Old element IDs to delete
elements_to_delete = [
    # Slide 0
    "textbox_1795425676387247000_3", "textbox_1795425676387247000_4", "textbox_1795425676387247000_5",
    "shape_1795425676387247000_6", "shape_1795425676387247000_7", "shape_1795425676387247000_8",
    "textbox_1795425676387247000_9", "shape_1795425676387247000_10", "shape_1795425676387247000_11",
    "textbox_1795425676387247000_12", "shape_1795425676387247000_13", "shape_1795425676387247000_14",
    "textbox_1795425676387247000_15",
    # Slide 1
    "textbox_1795425676387247000_19", "textbox_1795425676387247000_20", "textbox_1795425676387247000_21",
    "shape_1795425676387247000_22", "shape_1795425676387247000_23", "textbox_1795425676387247000_24",
    "shape_1795425676387247000_25", "shape_1795425676387247000_26", "textbox_1795425676387247000_27",
    "shape_1795425676387247000_28", "shape_1795425676387247000_29", "textbox_1795425676387247000_30",
    # Slide 2
    "textbox_1795425676387247000_34", "textbox_1795425676387247000_35", "textbox_1795425676387247000_36",
    "shape_1795425676387247000_37", "shape_1795425676387247000_38", "textbox_1795425676387247000_39",
    "textbox_1795425676387247000_40", "shape_1795425676387247000_41", "shape_1795425676387752000_42",
    "textbox_1795425676387752000_43", "textbox_1795425676387752000_44", "shape_1795425676387788700_45",
    "shape_1795425676387788700_46", "textbox_1795425676387788700_47", "textbox_1795425676387788700_48",
    "shape_1795425676387788700_49", "shape_1795425676387788700_50", "textbox_1795425676387788700_51",
    "textbox_1795425676387788700_52",
    # Slide 3
    "textbox_1795425676387788700_56", "textbox_1795425676387788700_57", "textbox_1795425676387788700_58",
    "shape_1795425676387788700_59", "shape_1795425676387788700_60", "textbox_1795425676387788700_61",
    "textbox_1795425676387788700_62", "shape_1795425676387788700_63", "shape_1795425676387788700_64",
    "textbox_1795425676387788700_65", "textbox_1795425676387788700_66", "shape_1795425676387788700_67",
    "shape_1795425676387788700_68", "textbox_1795425676387788700_69", "textbox_1795425676387788700_70",
    "shape_1795425676387788700_71", "shape_1795425676387788700_72", "textbox_1795425676387788700_73",
    "textbox_1795425676387788700_74"
]

ops = []

# Step 1: Delete all old elements
for eid in elements_to_delete:
    ops.append({"op": "delete-element", "element": eid})

# Slide IDs
SID_0 = "p"
SID_1 = "slide_1795425676387247000_17"
SID_2 = "slide_1795425676387247000_32"
SID_3 = "slide_1795425676387788700_54"

# ==============================================================================
# SLIDE 1: Simple Title Page (White, No Graphics, No Colors)
# ==============================================================================
ops.append({"op": "set-background", "slide": SID_0, "color": "#FFFFFF"})

# Clean simple title
ops.append({
    "op": "add-textbox", "slide": SID_0,
    "text": "2D Geometric Pattern Matching Engine",
    "x": 60, "y": 140, "width": 600, "height": 60,
    "font_size": 30, "bold": True, "color": "#111827", "font_family": "Montserrat"
})

# Clean simple subtitle
ops.append({
    "op": "add-textbox", "slide": SID_0,
    "text": "Technical Overview: Training, Matching, and Visual Diagnostics",
    "x": 60, "y": 205, "width": 600, "height": 35,
    "font_size": 15, "bold": False, "color": "#4B5563", "font_family": "Open Sans"
})

# Clean simple meta line
ops.append({
    "op": "add-textbox", "slide": SID_0,
    "text": "In-House Machine Vision Core  |  Algorithm Architecture Summary",
    "x": 60, "y": 255, "width": 600, "height": 25,
    "font_size": 11, "bold": False, "color": "#9CA3AF", "font_family": "Open Sans"
})

ops.append({
    "op": "set-notes", "slide": SID_0,
    "text": "Simple, clean title page for the in-house 2D geometric pattern matching engine technical overview."
})


# ==============================================================================
# SLIDE 2: Simple Overview of Training
# ==============================================================================
ops.append({"op": "set-background", "slide": SID_1, "color": "#F8FAFC"})

# Header
ops.append({
    "op": "add-textbox", "slide": SID_1,
    "text": "STAGE 1: TEMPLATE LEARNING",
    "x": 40, "y": 25, "width": 640, "height": 18,
    "font_size": 10, "bold": True, "color": "#475569", "font_family": "Montserrat"
})
ops.append({
    "op": "add-textbox", "slide": SID_1,
    "text": "Training Pipeline Overview",
    "x": 40, "y": 45, "width": 640, "height": 32,
    "font_size": 22, "bold": True, "color": "#0F172A", "font_family": "Montserrat"
})
ops.append({
    "op": "add-textbox", "slide": SID_1,
    "text": "Extracts a sparse, rotation-invariant edge-gradient model from a single reference image.",
    "x": 40, "y": 80, "width": 640, "height": 22,
    "font_size": 11, "bold": False, "color": "#64748B", "font_family": "Open Sans"
})

# 4 Sequence Cards
card_w = 148
card_y = 115
card_h = 250

train_cards = [
    ("1. ROI Extraction",
     "• User selects an oriented box (center, size, angle) over the part.\n\n"
     "• An affine warp crops an upright canonical image patch.\n\n"
     "• Discards excess background pixels outside the region."),
    ("2. Edge Detection",
     "• Applies a 5×5 Gaussian filter to suppress camera sensor noise.\n\n"
     "• Detects object boundaries using Canny edge detection.\n\n"
     "• Automatically falls back to Sobel magnitude if edges are faint."),
    ("3. Feature Sampling",
     "• Samples key edge points at uniform intervals (~3 px).\n\n"
     "• Enforces a strict budget cap (50 to 2,000 points).\n\n"
     "• Keeps memory compact and search times predictable."),
    ("4. Model Storage",
     "• Stores 2D relative position (px, py) for every point.\n\n"
     "• Stores unit gradient vectors (vx, vy) for edge directions.\n\n"
     "• Precomputes rotated direction tables across all 360°.")
]

for idx, (title, body) in enumerate(train_cards):
    cx = 40 + idx * (card_w + 16)
    ops.append({"op": "add-shape", "slide": SID_1, "shape_type": "RECTANGLE", "x": cx, "y": card_y, "width": card_w, "height": card_h, "background_color": "#FFFFFF"})
    ops.append({"op": "add-shape", "slide": SID_1, "shape_type": "RECTANGLE", "x": cx, "y": card_y, "width": card_w, "height": 3, "background_color": "#0F172A"})
    ops.append({
        "op": "add-textbox", "slide": SID_1,
        "text": title,
        "x": cx + 10, "y": card_y + 12, "width": card_w - 20, "height": 26,
        "font_size": 11, "bold": True, "color": "#0F172A", "font_family": "Montserrat"
    })
    ops.append({
        "op": "add-textbox", "slide": SID_1,
        "text": body,
        "x": cx + 10, "y": card_y + 42, "width": card_w - 20, "height": card_h - 52,
        "font_size": 9.5, "bold": False, "color": "#334155", "font_family": "Open Sans", "line_spacing": 125
    })

ops.append({
    "op": "set-notes", "slide": SID_1,
    "text": "Overview of the Training pipeline: (1) Rotated ROI extraction, (2) Gaussian smoothing and edge detection, (3) Uniform point sampling with budget cap, and (4) Storing normalized gradient vectors and precomputed rotation tables."
})


# ==============================================================================
# SLIDE 3: Simple Overview of Matching
# ==============================================================================
ops.append({"op": "set-background", "slide": SID_2, "color": "#F8FAFC"})

# Header
ops.append({
    "op": "add-textbox", "slide": SID_2,
    "text": "STAGE 2: ONLINE DETECTION",
    "x": 40, "y": 25, "width": 640, "height": 18,
    "font_size": 10, "bold": True, "color": "#475569", "font_family": "Montserrat"
})
ops.append({
    "op": "add-textbox", "slide": SID_2,
    "text": "Matching Pipeline Overview",
    "x": 40, "y": 45, "width": 640, "height": 32,
    "font_size": 22, "bold": True, "color": "#0F172A", "font_family": "Montserrat"
})
ops.append({
    "op": "add-textbox", "slide": SID_2,
    "text": "Hierarchical coarse-to-fine search to detect, align, and refine object instances in test frames.",
    "x": 40, "y": 80, "width": 640, "height": 22,
    "font_size": 11, "bold": False, "color": "#64748B", "font_family": "Open Sans"
})

match_cards = [
    ("1. Image Pyramid",
     "• Converts incoming test image to single-channel grayscale.\n\n"
     "• Builds multi-level Gaussian pyramid for coarse-to-fine search.\n\n"
     "• Computes normalized image gradient vectors at required levels."),
    ("2. Coarse Scan",
     "• Scans the coarsest pyramid level across precomputed angles.\n\n"
     "• Computes vector dot products of model vs image gradients (AVX2).\n\n"
     "• Gates candidate positions clearing the minimum score threshold."),
    ("3. Pyramid Descent",
     "• Tracks top candidate poses down through finer pyramid levels.\n\n"
     "• Progressively tightens spatial search windows and angle step.\n\n"
     "• Prunes false positive candidates as resolution increases."),
    ("4. Sub-Pixel Fit",
     "• Evaluates 3×3 score neighborhood around the peak score.\n\n"
     "• Fits quadratic parabolas for sub-pixel (X, Y) and sub-degree angle.\n\n"
     "• Suppresses overlapping duplicate boxes (NMS) to output final poses.")
]

for idx, (title, body) in enumerate(match_cards):
    cx = 40 + idx * (card_w + 16)
    ops.append({"op": "add-shape", "slide": SID_2, "shape_type": "RECTANGLE", "x": cx, "y": card_y, "width": card_w, "height": card_h, "background_color": "#FFFFFF"})
    ops.append({"op": "add-shape", "slide": SID_2, "shape_type": "RECTANGLE", "x": cx, "y": card_y, "width": card_w, "height": 3, "background_color": "#0F172A"})
    ops.append({
        "op": "add-textbox", "slide": SID_2,
        "text": title,
        "x": cx + 10, "y": card_y + 12, "width": card_w - 20, "height": 26,
        "font_size": 11, "bold": True, "color": "#0F172A", "font_family": "Montserrat"
    })
    ops.append({
        "op": "add-textbox", "slide": SID_2,
        "text": body,
        "x": cx + 10, "y": card_y + 42, "width": card_w - 20, "height": card_h - 52,
        "font_size": 9.5, "bold": False, "color": "#334155", "font_family": "Open Sans", "line_spacing": 125
    })

ops.append({
    "op": "set-notes", "slide": SID_2,
    "text": "Overview of the Matching pipeline: (1) Image pyramid generation, (2) Coarse raster grid scan using dot products, (3) Pyramid descent candidate refinement, and (4) Parabolic sub-pixel peak interpolation and Non-Maximum Suppression."
})


# ==============================================================================
# SLIDE 4: Visual Diagnostics
# ==============================================================================
ops.append({"op": "set-background", "slide": SID_3, "color": "#F8FAFC"})

# Header
ops.append({
    "op": "add-textbox", "slide": SID_3,
    "text": "INSPECTION & VERIFICATION",
    "x": 40, "y": 25, "width": 640, "height": 18,
    "font_size": 10, "bold": True, "color": "#475569", "font_family": "Montserrat"
})
ops.append({
    "op": "add-textbox", "slide": SID_3,
    "text": "Visual Diagnostics & Feature Verification",
    "x": 40, "y": 45, "width": 640, "height": 32,
    "font_size": 22, "bold": True, "color": "#0F172A", "font_family": "Montserrat"
})
ops.append({
    "op": "add-textbox", "slide": SID_3,
    "text": "Per-point gradient alignment checks provide transparent verification of part presence, damage, and occlusion.",
    "x": 40, "y": 80, "width": 640, "height": 22,
    "font_size": 11, "bold": False, "color": "#64748B", "font_family": "Open Sans"
})

# 2 Large Cards
card2_w = 310
card2_y = 115
card2_h = 250

# Left Card: Point Classification
ops.append({"op": "add-shape", "slide": SID_3, "shape_type": "RECTANGLE", "x": 40, "y": card2_y, "width": card2_w, "height": card2_h, "background_color": "#FFFFFF"})
ops.append({"op": "add-shape", "slide": SID_3, "shape_type": "RECTANGLE", "x": 40, "y": card2_y, "width": card2_w, "height": 3, "background_color": "#0F172A"})
ops.append({
    "op": "add-textbox", "slide": SID_3,
    "text": "POINT-BY-POINT ALIGNMENT",
    "x": 55, "y": card2_y + 12, "width": card2_w - 30, "height": 22,
    "font_size": 11, "bold": True, "color": "#0F172A", "font_family": "Montserrat"
})
ops.append({
    "op": "add-textbox", "slide": SID_3,
    "text": "Every model point evaluates local gradient vector alignment:\n\n"
            "🟢 Green Points (Strong Match):\n"
            "• Vector dot product > 0.75.\n"
            "• Edge feature is cleanly present and correctly oriented.\n\n"
            "🟡 Yellow Points (Marginal Match):\n"
            "• Vector dot product between 0.40 and 0.75.\n"
            "• Feature present with minor deviation or surface texture noise.\n\n"
            "🔴 Red Points (Poor / Missing):\n"
            "• Vector dot product < 0.40.\n"
            "• Feature is missing, occluded, chipped, or deformed.",
    "x": 55, "y": card2_y + 36, "width": card2_w - 30, "height": card2_h - 46,
    "font_size": 9.5, "bold": False, "color": "#334155", "font_family": "Open Sans", "line_spacing": 120
})

# Right Card: Diagnostics & Contour
ops.append({"op": "add-shape", "slide": SID_3, "shape_type": "RECTANGLE", "x": 370, "y": card2_y, "width": card2_w, "height": card2_h, "background_color": "#FFFFFF"})
ops.append({"op": "add-shape", "slide": SID_3, "shape_type": "RECTANGLE", "x": 370, "y": card2_y, "width": card2_w, "height": 3, "background_color": "#0F172A"})
ops.append({
    "op": "add-textbox", "slide": SID_3,
    "text": "METRICS & CONTOUR RE-PROJECTION",
    "x": 385, "y": card2_y + 12, "width": card2_w - 30, "height": 22,
    "font_size": 11, "bold": True, "color": "#0F172A", "font_family": "Montserrat"
})
ops.append({
    "op": "add-textbox", "slide": SID_3,
    "text": "Provides actionable data beyond a single match score:\n\n"
            "• Quantitative Metrics: Reports exact counts (ng, ny, nr) and percentages (% Green, % Yellow, % Red) per instance.\n\n"
            "• Defect Identification: Distinguishes between global lighting changes vs localized missing geometry or damage.\n\n"
            "• Contour Re-projection: Projects the trained template contours onto the detected pose for live operator overlay.\n\n"
            "• High Reliability: Prevents false acceptances by confirming that key structural features are physically present.",
    "x": 385, "y": card2_y + 36, "width": card2_w - 30, "height": card2_h - 46,
    "font_size": 9.5, "bold": False, "color": "#334155", "font_family": "Open Sans", "line_spacing": 125
})

ops.append({
    "op": "set-notes", "slide": SID_3,
    "text": "Overview of Visual Diagnostics: (1) Point-by-point gradient vector alignment with Green/Yellow/Red thresholds, and (2) Inspection metrics, defect identification, and contour re-projection."
})

# Save batch
batch_file = "batch_4slides.json"
with open(batch_file, "w") as f:
    json.dump(ops, f, indent=2)

print(f"Total operations in batch: {len(ops)}")

# Run batch
cmd = f'$env:AGY_ACCOUNT = "gopikamadambath04@gmail.com"; gslides mutate batch {PRES_ID} -f {batch_file} --json'
res = subprocess.run(["powershell", "-Command", cmd], capture_output=True, text=True)
print("STDOUT:", res.stdout)
if res.stderr:
    print("STDERR:", res.stderr)
