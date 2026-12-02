import os
import shutil
import docx
from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_ALIGN_VERTICAL
from docx.oxml import parse_xml, OxmlElement
from docx.oxml.ns import nsdecls, qn

# --- Color Palette (Industrial Machine Vision Teal & Charcoal) ---
COLOR_TEAL_HEX = "00A098"       # Primary Teal (#00A098)
COLOR_DARK_HEX = "2F3542"       # Dark Charcoal
COLOR_GRAY_HEX = "747D8C"       # Muted Gray
COLOR_LIGHT_HEX = "F1F8F7"      # Light Teal tint for tables
COLOR_CALLOUT_HEX = "E8F6F5"    # Callout background
COLOR_BORDER_HEX = "BDC3C7"     # Subtle border

RGB_TEAL = RGBColor(0x00, 0xA0, 0x98)
RGB_DARK = RGBColor(0x2F, 0x35, 0x42)
RGB_GRAY = RGBColor(0x74, 0x7D, 0x8C)
RGB_BLACK = RGBColor(0x33, 0x33, 0x33)

def set_cell_shading(cell, color_hex):
    shd = parse_xml(f'<w:shd {nsdecls("w")} w:fill="{color_hex}"/>')
    cell._tc.get_or_add_tcPr().append(shd)

def set_cell_margins(cell, top=140, bottom=140, left=160, right=160):
    # values in twips (1 pt = 20 twips)
    tcPr = cell._tc.get_or_add_tcPr()
    tcMar = parse_xml(f'<w:tcMar {nsdecls("w")}>'
                      f'<w:top w:w="{top}" w:type="dxa"/>'
                      f'<w:bottom w:w="{bottom}" w:type="dxa"/>'
                      f'<w:left w:w="{left}" w:type="dxa"/>'
                      f'<w:right w:w="{right}" w:type="dxa"/>'
                      f'</w:tcMar>')
    tcPr.append(tcMar)

def set_table_borders(table, border_color=COLOR_BORDER_HEX):
    tblPr = table._tbl.tblPr
    borders = parse_xml(f'<w:tblBorders {nsdecls("w")}>'
                        f'<w:top w:val="single" w:sz="6" w:space="0" w:color="{COLOR_TEAL_HEX}"/>'
                        f'<w:bottom w:val="single" w:sz="8" w:space="0" w:color="{COLOR_TEAL_HEX}"/>'
                        f'<w:left w:val="none"/>'
                        f'<w:right w:val="none"/>'
                        f'<w:insideH w:val="single" w:sz="4" w:space="0" w:color="{border_color}"/>'
                        f'<w:insideV w:val="none"/>'
                        f'</w:tblBorders>')
    tblPr.append(borders)

def add_callout(doc, text, bold_prefix=""):
    tbl = doc.add_table(rows=1, cols=1)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    cell = tbl.cell(0, 0)
    cell.width = Inches(6.8)
    set_cell_shading(cell, COLOR_CALLOUT_HEX)
    set_cell_margins(cell, top=140, bottom=140, left=200, right=160)
    
    # Custom left-only thick teal border
    tcPr = cell._tc.get_or_add_tcPr()
    borders = parse_xml(f'<w:tcBorders {nsdecls("w")}>'
                        f'<w:top w:val="none"/>'
                        f'<w:left w:val="single" w:sz="24" w:space="0" w:color="{COLOR_TEAL_HEX}"/>'
                        f'<w:bottom w:val="none"/>'
                        f'<w:right w:val="none"/>'
                        f'</w:tcBorders>')
    tcPr.append(borders)
    
    p = cell.paragraphs[0]
    p.paragraph_format.space_before = Pt(2)
    p.paragraph_format.space_after = Pt(2)
    p.paragraph_format.line_spacing = 1.15
    if bold_prefix:
        r_pre = p.add_run(bold_prefix + " ")
        r_pre.bold = True
        r_pre.font.name = "Segoe UI"
        r_pre.font.size = Pt(10)
        r_pre.font.color.rgb = RGB_TEAL
    r_body = p.add_run(text)
    r_body.font.name = "Segoe UI"
    r_body.font.size = Pt(10)
    r_body.font.color.rgb = RGB_DARK
    
    # Add subtle spacing paragraph after table
    sp = doc.add_paragraph()
    sp.paragraph_format.space_before = Pt(0)
    sp.paragraph_format.space_after = Pt(6)

def format_paragraph(p, space_before=0, space_after=6, line_spacing=1.15):
    p.paragraph_format.space_before = Pt(space_before)
    p.paragraph_format.space_after = Pt(space_after)
    p.paragraph_format.line_spacing = line_spacing

def add_styled_heading(doc, text, level):
    p = doc.add_paragraph()
    if level == 1:
        format_paragraph(p, space_before=16, space_after=6)
        r = p.add_run(text)
        r.font.name = "Segoe UI Semibold"
        r.font.size = Pt(15)
        r.bold = True
        r.font.color.rgb = RGB_TEAL
    elif level == 2:
        format_paragraph(p, space_before=12, space_after=4)
        r = p.add_run(text)
        r.font.name = "Segoe UI Semibold"
        r.font.size = Pt(12)
        r.bold = True
        r.font.color.rgb = RGB_DARK
    elif level == 3:
        format_paragraph(p, space_before=8, space_after=2)
        r = p.add_run(text)
        r.font.name = "Segoe UI Semibold"
        r.font.size = Pt(11)
        r.bold = True
        r.font.color.rgb = RGB_DARK
    return p

def add_body_p(doc, text, bold_prefix="", space_after=6):
    p = doc.add_paragraph()
    format_paragraph(p, space_before=0, space_after=space_after)
    if bold_prefix:
        r_pre = p.add_run(bold_prefix + " ")
        r_pre.bold = True
        r_pre.font.name = "Segoe UI"
        r_pre.font.size = Pt(10)
        r_pre.font.color.rgb = RGB_DARK
    r = p.add_run(text)
    r.font.name = "Segoe UI"
    r.font.size = Pt(10)
    r.font.color.rgb = RGB_BLACK
    return p

def add_bullet_p(doc, text, bold_prefix="", level=0):
    p = doc.add_paragraph(style='List Bullet')
    format_paragraph(p, space_before=1, space_after=3)
    p.paragraph_format.left_indent = Inches(0.25 * (level + 1))
    if bold_prefix:
        r_pre = p.add_run(bold_prefix + " ")
        r_pre.bold = True
        r_pre.font.name = "Segoe UI"
        r_pre.font.size = Pt(10)
        r_pre.font.color.rgb = RGB_DARK
    r = p.add_run(text)
    r.font.name = "Segoe UI"
    r.font.size = Pt(10)
    r.font.color.rgb = RGB_BLACK
    return p

def main():
    doc = Document()
    
    # Page setup - Standard 0.85 in margins
    for section in doc.sections:
        section.top_margin = Inches(0.8)
        section.bottom_margin = Inches(0.8)
        section.left_margin = Inches(0.85)
        section.right_margin = Inches(0.85)

    # -------------------------------------------------------------
    # HEADER / TITLE BLOCK
    # -------------------------------------------------------------
    p_title = doc.add_paragraph()
    format_paragraph(p_title, space_before=0, space_after=2)
    r_title = p_title.add_run("In-House 2D Geometric Pattern Matching Engine")
    r_title.font.name = "Segoe UI"
    r_title.font.size = Pt(22)
    r_title.bold = True
    r_title.font.color.rgb = RGB_TEAL

    p_sub = doc.add_paragraph()
    format_paragraph(p_sub, space_before=2, space_after=8)
    r_sub = p_sub.add_run("Baseline Architecture Summary & Technical Handover for Next-Generation Development")
    r_sub.font.name = "Segoe UI"
    r_sub.font.size = Pt(11.5)
    r_sub.font.color.rgb = RGB_GRAY

    # Metadata Table
    meta_tbl = doc.add_table(rows=1, cols=4)
    meta_tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    meta_col_widths = [Inches(1.6), Inches(1.8), Inches(1.7), Inches(1.7)]
    meta_data = [
        ("Document Version", "1.0 (Handover Release)"),
        ("Current Core Baseline", "C++17 / AVX2 / OpenCV"),
        ("Target Workload", "5–12 MP Industrial Frames"),
        ("Target Collaborator Goal", "Next-Gen Pure Vector Core")
    ]
    for i, (k, v) in enumerate(meta_data):
        c = meta_tbl.cell(0, i)
        c.width = meta_col_widths[i]
        set_cell_shading(c, "F5F6F8")
        set_cell_margins(c, top=80, bottom=80, left=100, right=100)
        p = c.paragraphs[0]
        format_paragraph(p, space_before=0, space_after=0)
        r1 = p.add_run(k + "\n")
        r1.font.name = "Segoe UI"
        r1.font.size = Pt(8.5)
        r1.font.color.rgb = RGB_GRAY
        r2 = p.add_run(v)
        r2.font.name = "Segoe UI Semibold"
        r2.font.size = Pt(9.5)
        r2.bold = True
        r2.font.color.rgb = RGB_DARK
        
    set_table_borders(meta_tbl, border_color="E0E0E0")
    
    p_div = doc.add_paragraph()
    format_paragraph(p_div, space_before=4, space_after=8)

    # -------------------------------------------------------------
    # 1. EXECUTIVE SUMMARY & OBJECTIVE
    # -------------------------------------------------------------
    add_styled_heading(doc, "1. Executive Summary & Objective", level=1)
    
    add_body_p(doc, 
        "This document provides a concise, direct technical summary of our current in-house 2D Geometric Pattern "
        "Matching Engine (vision_gm / GeometricEngine). It serves as the baseline technical handover for external engineering "
        "collaborators tasked with building a next-generation geometric matching engine from scratch.")

    add_callout(doc,
        "Handover Goal: Transition from our existing edge-gradient raster pyramid baseline into a production-grade, pure "
        "vector-based geometric matching engine. The new engine must natively achieve wide scale invariance (0.5× to 2.0×), "
        "perspective/tilt tolerance (affine 6-DoF), heavy occlusion handling (≥50%), and sub-50 ms execution latency on 5–12 MP industrial frames.",
        bold_prefix="Core Mission:")

    add_body_p(doc,
        "Our in-house engine currently achieves reliable inspection performance (< 100 ms per frame) with full 360° rotation invariance, "
        "multi-instance detection, sub-pixel accuracy, and feature-level quality diagnostics. However, because its search mechanism relies "
        "on raster pixel grids and image pyramids, handling large scale variations or out-of-plane perspective tilt causes combinatorial search "
        "slowdown. This summary outlines exactly how the baseline works, its architectural strengths, and the technical specifications required "
        "for the next-generation engine.")

    # -------------------------------------------------------------
    # 2. CURRENT IN-HOUSE ENGINE ARCHITECTURE
    # -------------------------------------------------------------
    add_styled_heading(doc, "2. Current Engine Architecture & Pipeline", level=1)

    add_body_p(doc,
        "The engine operates in two decoupled phases: Offline Model Training (template learning) and Online Detection "
        "(matching and sub-pixel localization). The core engine has zero Qt or UI dependencies, linking strictly with OpenCV and the standard library.")

    add_styled_heading(doc, "2.1 Phase 1: Model Training Pipeline (One-Time per Part)", level=2)
    add_bullet_p(doc, "The user specifies a rotated bounding box (cx, cy, w, h, θ). The engine applies an affine warp to extract an upright, canonical patch, eliminating bounding-box background clutter.", bold_prefix="Rotated ROI Extraction:")
    add_bullet_p(doc, "Applies a 5×5 Gaussian filter with automatic standard deviation estimation (σ ≈ 1.1) to eliminate high-frequency sensor noise.", bold_prefix="Gaussian Preprocessing:")
    add_bullet_p(doc, "Derives dynamic hysteresis thresholds via Otsu prominence on gradient magnitude. If Canny yields < 0.2% edge pixels (diffuse edges or low contrast), it automatically falls back to Sobel magnitude thresholding.", bold_prefix="Dual-Mode Edge Extraction:")
    add_bullet_p(doc, "Contour pixels are grouped and subsampled with a strict budget cap (50 to 2,000 points, nominal 3 px spacing). This cap guarantees bounded memory and execution time even on 12 MP images.", bold_prefix="Stratified Feature Sampling:")
    add_bullet_p(doc, "Each feature point is stored as a 2D position relative to the template centroid (px, py) and a normalized 2D gradient orientation vector (vx, vy) = (cos φ, sin φ).", bold_prefix="Vector Representation:")
    add_bullet_p(doc, "Constructs coarse-to-fine model decimation levels for pyramid descent and precomputes rotated vector coordinate tables across the angular search range (±180°).", bold_prefix="Pyramid & Rotation Tables:")

    add_styled_heading(doc, "2.2 Phase 2: Online Matching Pipeline (Per-Frame Execution)", level=2)
    add_bullet_p(doc, "Constructs a multi-scale Gaussian image pyramid. Gradients are lazily populated only on levels where candidate refinement takes place.", bold_prefix="Image Pyramid Build:")
    add_bullet_p(doc, "At the coarsest pyramid level, a high-speed raster grid scan tests all precomputed angles. Scoring uses the normalized sum of dot products between model vectors and image gradient vectors, accelerated via AVX2 SIMD masked-gather instructions:", bold_prefix="Coarse Raster Grid Scan:")

    # Scoring Formula Callout
    add_callout(doc,
        "Score = (1 / N) * Σ max(0, v_model,i · v_image(p_i))  |  Evaluated only where image gradient magnitude exceeds noise threshold.",
        bold_prefix="Inner-Loop Dot Product Scoring:")

    add_bullet_p(doc, "Candidates clearing the coarse acceptance gate (coarse_gate = 0.40) are ranked, and the top N hypotheses (max 500) enter pyramid descent.", bold_prefix="Hypothesis Gating:")
    add_bullet_p(doc, "Surviving candidates are tracked down intermediate pyramid levels, progressively pruning false positives and tightening position/angle.", bold_prefix="Pyramid Descent Refinement:")
    add_bullet_p(doc, "Evaluates a 3×3 score neighborhood around the peak to fit continuous quadratic parabolas, yielding sub-pixel (x, y), sub-degree angle (θ), and refined scale (s).", bold_prefix="Sub-Pixel & Sub-Degree Fit:")
    add_bullet_p(doc, "Detections sharing > 30–35% bounding area overlap are suppressed, retaining only the highest-scoring true instance.", bold_prefix="Non-Maximum Suppression (NMS):")
    add_bullet_p(doc, "Every model point on the accepted instance is classified by its local dot product: Green (≥ 0.75), Yellow (0.40–0.75), or Red (< 0.40). Reports exact counts and percentages (pct_g, pct_y, pct_r).", bold_prefix="Feature Quality Diagnostics:")

    # -------------------------------------------------------------
    # 3. BASELINE STRENGTHS VS. CURRENT LIMITATIONS
    # -------------------------------------------------------------
    add_styled_heading(doc, "3. Baseline Strengths vs. Architectural Bottlenecks", level=1)
    
    add_body_p(doc,
        "Understanding where the current engine succeeds and where it encounters architectural limits is essential for the from-scratch redesign:")

    add_styled_heading(doc, "Key Strengths of Current In-House Baseline", level=2)
    add_bullet_p(doc, "Consistently executes under 100 ms on 5–12 MP industrial frames on standard multi-core x64 CPUs.", bold_prefix="Demonstrated Speed:")
    add_bullet_p(doc, "Normalized gradient vectors eliminate dependence on absolute pixel intensities, handling severe contrast shifts and non-uniform ambient light.", bold_prefix="Illumination Invariance:")
    add_bullet_p(doc, "Parabolic fitting yields stable sub-pixel center coordinates and sub-degree orientation.", bold_prefix="High Sub-Pixel Accuracy:")
    add_bullet_p(doc, "Pure C++ core (OpenCV only, zero Qt), clean three-tier separation (Engine -> Controller -> UI), and batch processing API (processBatch).", bold_prefix="Modular Software Design:")
    add_bullet_p(doc, "G/Y/R point breakdown provides immediate visual and numerical root-cause verification for defective or partially missing parts.", bold_prefix="Actionable Diagnostics:")

    add_styled_heading(doc, "Critical Bottlenecks (Why Building From Scratch is Required)", level=2)
    add_bullet_p(doc, "Search is intrinsically coupled to raster pixels and image pyramids. Generating and scanning dense 2D pyramids consumes significant memory bandwidth and limits further latency reduction.", bold_prefix="1. Raster Grid Coupling:")
    add_bullet_p(doc, "The current engine is limited to 0.90×–1.10× scale. Extending this to 0.5×–2.0× within a raster pyramid creates a combinatorial explosion in pyramid levels, candidate hypotheses, and execution time.", bold_prefix="2. Narrow Scale Invariance:")
    add_bullet_p(doc, "The engine assumes strict 2D planar motion. Out-of-plane camera tilt, part bowing, or non-perpendicular conveyor views break rigid raster correlation and cause instant score collapse.", bold_prefix="3. Planar 2D Restriction (No Tilt):")
    add_bullet_p(doc, "Because score is an unweighted average dot product, missing 40–50% of edges drops the total score below typical detection thresholds, causing false negatives. Lacks robust statistical M-estimators (e.g. Tukey / Huber loss).", bold_prefix="4. Occlusion Fragility:")
    add_bullet_p(doc, "Dense background textures or repetitive mechanical contours generate numerous accidental gradient alignments during coarse raster scans.", bold_prefix="5. Background Clutter False Hits:")

    # -------------------------------------------------------------
    # 4. TARGET SPECIFICATIONS FOR NEXT-GEN ENGINE
    # -------------------------------------------------------------
    add_styled_heading(doc, "4. Next-Gen Engine Target Specifications (Collaborator Scope)", level=1)

    add_body_p(doc,
        "The collaborator will build a production-grade, pure vector-based geometric matching engine. The table below "
        "contrasts our in-house baseline against the required targets for the new system:")

    # Comparison Table
    tbl_comp = doc.add_table(rows=8, cols=4)
    tbl_comp.alignment = WD_TABLE_ALIGNMENT.CENTER
    set_table_borders(tbl_comp, border_color="CBD5E1")

    col_widths = [Inches(1.3), Inches(1.8), Inches(1.9), Inches(1.8)]

    headers = ["Parameter", "Current In-House Baseline", "Next-Gen Target (Collaborator)", "Technical Objective"]
    for c_idx, h in enumerate(headers):
        cell = tbl_comp.cell(0, c_idx)
        cell.width = col_widths[c_idx]
        set_cell_shading(cell, COLOR_TEAL_HEX)
        set_cell_margins(cell, top=140, bottom=140, left=140, right=140)
        p = cell.paragraphs[0]
        format_paragraph(p, space_before=0, space_after=0)
        r = p.add_run(h)
        r.font.name = "Segoe UI Semibold"
        r.font.size = Pt(9.5)
        r.bold = True
        r.font.color.rgb = RGBColor(0xFF, 0xFF, 0xFF)

    comp_rows = [
        ("Matching Paradigm", 
         "Edge-gradient raster grid search", 
         "Pure vector geometric matching", 
         "Match geometric primitives (chords, segments, edgels) without raster grids"),
        ("Execution Speed", 
         "< 100 ms per image (5–12 MP)", 
         "< 50 ms per image (5–12 MP)", 
         "Sub-50 ms deterministic budget on industrial inspection frames"),
        ("Scale Range", 
         "Narrow: 0.90× to 1.10×", 
         "Wide: 0.50× to 2.00× continuous", 
         "Scale-invariant chord ratios / Hough voting without combinatorial slowdown"),
        ("Pose Degrees of Freedom", 
         "2D Rigid: Translation (x, y), Rotation (θ)", 
         "Affine 6-DoF (Tilt, Shear, Skew)", 
         "Compensates for moderate out-of-plane camera tilt and perspective skew"),
        ("Occlusion Tolerance", 
         "Tolerates ~20–30% missing edges", 
         "Robust under 50% to 70% occlusion", 
         "Bounded M-estimators (Tukey/Huber loss) prevent missing parts from killing score"),
        ("Clutter Rejection", 
         "Linear dot product filtering", 
         "Relational geometric graph pruning", 
         "Eliminates false candidates in dense textures; strictly zero false accepts"),
        ("Accuracy", 
         "Sub-pixel (parabolic peak fit)", 
         "Sub-pixel: ≤ 0.05 px, ≤ 0.02°", 
         "High-precision gauging, anchoring, and robotic pick-and-place guidance")
    ]

    for r_idx, row in enumerate(comp_rows):
        bg = "FFFFFF" if r_idx % 2 == 0 else COLOR_LIGHT_HEX
        for c_idx, val in enumerate(row):
            cell = tbl_comp.cell(r_idx + 1, c_idx)
            cell.width = col_widths[c_idx]
            cell.vertical_alignment = WD_ALIGN_VERTICAL.CENTER
            set_cell_shading(cell, bg)
            set_cell_margins(cell, top=100, bottom=100, left=120, right=120)
            p = cell.paragraphs[0]
            format_paragraph(p, space_before=0, space_after=0)
            r = p.add_run(val)
            r.font.name = "Segoe UI"
            r.font.size = Pt(9.0)
            if c_idx == 0:
                r.bold = True
                r.font.color.rgb = RGB_DARK
            elif c_idx == 2:
                r.bold = True
                r.font.color.rgb = RGB_TEAL
            else:
                r.font.color.rgb = RGB_DARK

    p_div2 = doc.add_paragraph()
    format_paragraph(p_div2, space_before=4, space_after=6)

    # -------------------------------------------------------------
    # 5. EXPECTED NEXT-GEN ARCHITECTURE PIPELINE
    # -------------------------------------------------------------
    add_styled_heading(doc, "5. Expected Next-Generation Pipeline (Conceptual Blueprint)", level=1)

    add_body_p(doc,
        "Collaborators are encouraged to innovate their exact algorithmic approach, but the indicative "
        "flow is expected to span four vector-centric stages:")

    add_bullet_p(doc, "Extract sub-pixel continuous contour segments and vectorize them into geometric primitives (directed chords, line segments, circular arcs, or oriented edgel graphs). Represent shape models as topological vector graphs.", bold_prefix="1. Vector Primitive Extraction:")
    add_bullet_p(doc, "Quickly index and generate candidate pose hypotheses using scale-invariant and rotation-invariant geometric invariants (e.g., Generalized Hough Transform with chord lengths, pairwise geometric histograms, or geometric hashing) rather than dense sliding windows.", bold_prefix="2. Fast Invariant Hypothesis Generation:")
    add_bullet_p(doc, "Solve affine transformation parameters (x, y, θ, scale_x, scale_y, shear) directly in continuous vector space using robust optimization (e.g. Iterative Closest Contour / Levenberg-Marquardt with Tukey robust loss).", bold_prefix="3. Vector-Space Continuous Refinement:")
    add_bullet_p(doc, "Compute match quality using bounded robust scoring that rewards strong geometric alignment while capping penalties for missing (occluded) features, and cross-validate against relational geometry to reject clutter.", bold_prefix="4. Robust Verification & Scoring:")

    # -------------------------------------------------------------
    # 6. DELIVERABLES, API & INTEGRATION REQUIREMENTS
    # -------------------------------------------------------------
    add_styled_heading(doc, "6. Deliverables, API Contract & Partner Scope", level=1)

    add_styled_heading(doc, "Deliverables Expected from Collaborator", level=2)
    add_bullet_p(doc, "A clean, self-contained C++ library implementing the next-generation pure vector matching engine (Windows x64, MSVC, modern C++17/20, SIMD-accelerated).", bold_prefix="Production C++ Core Library:")
    add_bullet_p(doc, "A documented C and C++ API with zero GUI dependencies, defining clear structs for Model Training, Matching, Parameters, and Results.", bold_prefix="Public C/C++ API:")
    add_bullet_p(doc, "Python wrapper (PyBind11 or C API) allowing automated regression testing, evaluation scripts, and rapid benchmarking.", bold_prefix="Python Bindings:")
    add_bullet_p(doc, "Integration adapters to connect the new engine to our existing Qt6 desktop shell (MainWindow + canvas) and PatternMatchController.", bold_prefix="GUI & Controller Integration:")
    add_bullet_p(doc, "Comprehensive test suite verifying speed, accuracy, scale range (0.5×–2.0×), and occlusion tolerance (≥50%) across benchmark datasets.", bold_prefix="Validation & Benchmarks:")

    add_styled_heading(doc, "What TEAL Provides to the Collaborator", level=2)
    add_bullet_p(doc, "Standardized high-resolution (5–12 MP) industrial datasets covering nominal parts, multi-instance layouts, lighting shifts, heavy clutter, and 50%+ occlusions.", bold_prefix="TEAL Benchmark Datasets:")
    add_bullet_p(doc, "Our complete existing C++ Qt6 inspection desktop application, parameter probes, and visualization canvas for live testing.", bold_prefix="Inspection GUI Shell:")
    add_bullet_p(doc, "Access to our baseline algorithm source code, build scripts, and direct engineering collaboration for seamless handover.", bold_prefix="Engineering Collaboration:")

    # Save to workspace and downloads
    output_dir = r"c:\Users\Admin\Documents\PatternMatching\vision_GM_mask"
    output_path = os.path.join(output_dir, "InHouse_Geometric_Engine_Summary.docx")
    downloads_path = r"C:\Users\Admin\Downloads\InHouse_Geometric_Engine_Summary.docx"
    
    doc.save(output_path)
    shutil.copyfile(output_path, downloads_path)
    print(f"Successfully saved Word document to:\n 1) {output_path}\n 2) {downloads_path}")

if __name__ == "__main__":
    main()
