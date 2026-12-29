// written by s/steel.py
struct Recipe { const char* id; const char* name; double t, usd, low; int turned; };
static const Recipe RSTEEL[] = {
    { "stl_m_col", "Column 5 m", 0.95, 350, 0.000, 0 },
    { "stl_m_beam", "Floor beam 8 m", 1.16, 420, -0.000, 0 },
    { "stl_m_stair", "Stair, one storey", 1.47, 600, 0.000, 0 },
    { "stl_m_roof", "Roof 8 x 8 m", 2.73, 700, -0.075, 0 },
    { "stl_m_wall", "Wall 8 m", 1.16, 380, 0.000, 1 },
    { "stl_m_win", "Wall with windows", 1.26, 480, 0.000, 1 },
    { "stl_m_gate", "Wall with truck doorway", 1.05, 650, 0.000, 1 },
    { "stl_m_door", "Wall with door", 1.16, 520, 0.000, 1 },
    { "stl_girder", "Bridge girder 12 m", 2.62, 900, 0.000, 0 },
    { "stl_girder_s", "Bridge girder 6 m", 1.37, 500, 0.000, 0 },
    { "stl_rail", "Bridge guard rail 12 m", 0.95, 350, 0.000, 0 },
    { "stl_rail_s", "Bridge guard rail 6 m", 0.47, 200, 0.000, 0 },
    { "stl_colm", "Steel column 10 m", 1.37, 800, 0.000, 1 },
    { "stl_eave", "Eave beam 6 m", 0.32, 350, -0.000, 0 },
    { "stl_tsec1", "Tower section, bottom", 2.62, 900, -0.021, 0 },
    { "stl_tsec2", "Tower section, middle", 1.89, 700, -0.017, 0 },
    { "stl_tsec3", "Tower section, top", 1.26, 600, -0.014, 0 },
    { "stl_tarm", "Tower cross-arm", 0.95, 600, -0.022, 1 },
    { "stl_pipe", "Pipe section 12 m", 1.58, 350, 0.000, 0 },
    { "stl_pipe6", "Pipe section 6 m", 0.84, 200, 0.000, 0 },
};
static const Recipe RCONC[] = {
    { "stl_m_deck", "Floor 8 x 8 m", 6.83, 900, -0.075, 0 },
    { "stl_m_open", "Floor with stair opening", 5.46, 950, -0.030, 0 },
    { "stl_slab", "Bridge deck slab 12 x 3 m", 5.25, 700, -0.001, 1 },
    { "stl_slab2", "Bridge deck slab 6 x 3 m", 2.62, 400, -0.001, 1 },
    { "stl_rwall", "Retaining wall 6 m", 5.25, 300, 0.000, 1 },
    { "stl_culvert", "Culvert pipe 4 m", 4.20, 250, -0.030, 0 },
};
static const int NSTEEL = sizeof RSTEEL / sizeof *RSTEEL, NCONC = sizeof RCONC / sizeof *RCONC;
