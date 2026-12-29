// Add-ons: other mods bring pieces that bolt like ours, places for them, and machines for the grid. They say so in a file, mods\<their mod>\steel_addon.toml;
// modders/ADDON_GUIDE.txt describes it. Both of our DLLs read it while they are loaded, before anything asks for a table, and put its rows after our own.
// The packs are taken in the order of their names, so the rows are the same in every player's game
#pragma once
#include <deque>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <cmath>
#include <stdlib.h>
struct AddPiece { std::string id, title; double kg, reach; int same; std::vector<std::array<double, 3>> ends, eyes; std::vector<std::array<double, 4>> corners; std::vector<std::array<double, 6>> boxes; };      // same: how often it looks the same in one full turn
struct AddPlace { std::string piece, on, also; double at[3], turn, off[3], alsoAt[3]; bool bolted; };
struct AddMachine { std::string id, title, sound; double uses, makes, pay, cable[3], loud; int volt; bool waits; };
struct Addon { std::string pack, name; std::vector<AddPiece> pieces; std::vector<AddPlace> places; std::vector<AddMachine> machines; std::vector<std::string> wrong; };
static std::vector<Addon> addons; static std::vector<std::string> addIds;      // the ids of their pieces, sorted
static const char* keepText(const std::string& s) { static std::set<std::string> all_; return all_.insert(s).first->c_str(); }      // stays where it is for good
[[maybe_unused]] static const AddPiece* addPiece(const char* id) { if (addIds.empty()) return 0; static std::map<std::string, const AddPiece*> m; if (m.empty()) for (auto& a : addons) for (auto& p : a.pieces) m[p.id] = &p; auto q = m.find(id); return q == m.end() ? 0 : q->second; }
static bool added(const char* id) { if (addIds.empty()) return false; auto i = std::lower_bound(addIds.begin(), addIds.end(), id, [](const std::string& a, const char* b) { return strcmp(a.c_str(), b) < 0; }); return i != addIds.end() && *i == id; }
static bool ours(const char* id) { return !strncmp(id, "stl_", 4) || added(id); }
template <class T, size_t N> static std::vector<T> growOf(const T (&a)[N]) { return std::vector<T>(a, a + N); }      // a table of ours that add-ons may add to
// ---- the file: the part of TOML that it needs. [[table]], key = "text" | number | true | [ ... ], and # to the end of a line
struct TVal { char kind = 0; std::string s; double n = 0; std::vector<TVal> a; int line = 0; };      // s n b a
struct TTable { std::string name; int line; std::map<std::string, TVal> v; };
struct TRead {
    const std::string& t; size_t i = 0; int line = 1; std::string err;
    TRead(const std::string& s) : t(s) { if (!t.compare(0, 3, "\xEF\xBB\xBF")) i = 3; }
    char c() const { return i < t.size() ? t[i] : 0; }
    void skip(bool lines) { for (; i < t.size(); i++) { if (t[i] == '#') { while (i < t.size() && t[i] != '\n') i++; if (i >= t.size()) return; } if (t[i] == '\n') { if (!lines) return; line++; } else if (t[i] != ' ' && t[i] != '\t' && t[i] != '\r') return; } }
    bool bad(const char* w) { if (err.empty()) err = w; return false; }
    bool word(std::string* o) { o->clear(); while (isalnum((unsigned char)c()) || c() == '_' || c() == '-') *o += t[i++]; return !o->empty(); }
    bool val(TVal* v, int deep = 0) {
        v->line = line; if (c() == '"' || c() == '\'') { const char q = t[i++]; v->kind = 's'; while (c() && c() != q && c() != '\n') { if (q == '"' && c() == '\\') { i++; if (!c()) break; v->s += c() == 'n' ? ' ' : c(); i++; } else v->s += t[i++]; } if (c() != q) return bad("a text without its closing quote"); i++; return true; }
        if (c() == '[') { if (deep > 3) return bad("too many brackets"); i++; v->kind = 'a'; for (;;) { skip(true); if (c() == ']') { i++; return true; } TVal e; if (!val(&e, deep + 1)) return false; v->a.push_back(e); if (v->a.size() > 4000) return bad("a list that is too long"); skip(true); if (c() == ',') i++; else if (c() != ']') return bad("a comma or ] is missing in a list"); } }
        std::string w; while (isalnum((unsigned char)c()) || strchr("+-._", c() ? c() : ' ')) w += t[i++]; if (w == "true" || w == "false") { v->kind = 'b'; v->n = w == "true"; return true; }
        std::string d; for (char q : w) if (q != '_') d += q; char* e = 0; v->n = strtod(d.c_str(), &e); if (d.empty() || !e || *e || !std::isfinite(v->n) || isalpha((unsigned char)d[0])) return bad("a value that is neither a number, true, false, a \"text\" nor a [list]"); v->kind = 'n'; return true;
    }
    std::vector<TTable> all() {
        std::vector<TTable> o(1); o[0].line = 1; for (;;) { skip(true); if (i >= t.size()) return o; if (c() == '[') { const bool two = i + 1 < t.size() && t[i + 1] == '['; i += two ? 2 : 1; TTable n; n.line = line; if (!word(&n.name) || c() != ']') { bad("a [[table]] that cannot be read"); return o; } i += two ? 2 : 1; o.push_back(n); }
            else { std::string k; if (!word(&k)) { bad("a line that is not \"key = value\""); return o; } skip(false); if (c() != '=') { bad(("no = after " + k).c_str()); return o; } i++; skip(false); TVal v; if (!val(&v)) return o; if (o.back().v.count(k)) { bad((k + " stands there twice").c_str()); return o; } o.back().v[k] = v; }
            skip(false); if (c() && c() != '\n') { bad("something after the value"); return o; } if (o.size() > 6000) return o; }
    }
};
static bool addIdOk(const std::string& s) { if (s.size() < 3 || s.size() > 39) return false; for (char c : s) if (!(islower((unsigned char)c) || isdigit((unsigned char)c) || c == '_')) return false; return true; }
static Addon AddonRead(const std::string& pack, const std::string& text) {
    Addon A; A.pack = A.name = pack; auto say = [&](int line, const std::string& w) { if (A.wrong.size() < 30) A.wrong.push_back("line " + std::to_string(line) + ": " + w); };
    TRead R(text); std::vector<TTable> T = R.all(); if (!R.err.empty()) say(R.line, R.err + ". Nothing after it was read"); 
    { auto k = T[0].v.find("kit"); if (k == T[0].v.end() || k->second.kind != 'n') say(1, "\"kit = 1\" is missing at the top"); else if (k->second.n > 1) { say(k->second.line, "made for a newer Steel Building Kit: update it"); return A; } auto n = T[0].v.find("name"); if (n != T[0].v.end() && n->second.kind == 's' && !n->second.s.empty()) A.name = n->second.s.substr(0, 60); for (auto& q : T[0].v) if (q.first != "kit" && q.first != "name") say(q.second.line, "\"" + q.first + "\" is not known here"); }
    for (size_t j = 1; j < T.size(); j++) {
        TTable& t = T[j]; const size_t before = A.wrong.size(); std::set<std::string> used;
        auto get = [&](const char* k, char kind) -> const TVal* { used.insert(k); auto q = t.v.find(k); if (q == t.v.end()) return 0; if (q->second.kind != kind) { say(q->second.line, std::string(k) + (kind == 's' ? " has to be a \"text\"" : kind == 'n' ? " has to be a number" : kind == 'b' ? " has to be true or false" : " has to be a [list]")); return 0; } return &q->second; };
        auto num = [&](const char* k, double def, double lo, double hi) { const TVal* v = get(k, 'n'); if (!v) return def; if (v->n < lo || v->n > hi) { char b[96]; snprintf(b, sizeof b, "%s = %g: it has to be from %g to %g", k, v->n, lo, hi); say(v->line, b); return def; } return v->n; };
        auto txt = [&](const char* k, const std::string& def, size_t most) { const TVal* v = get(k, 's'); if (!v) return def; if (v->s.size() > most) { say(v->line, std::string(k) + " is too long"); return v->s.substr(0, most); } return v->s; };
        auto idOf = [&](const char* k, bool must) { const std::string s = txt(k, "", 60); if (s.empty()) { if (must) say(t.line, "[[" + t.name + "]] needs " + k); } else if (!addIdOk(s)) say(t.line, std::string(k) + " = \"" + s + "\": an id has 3 to 39 small letters, digits and _"); return s; };
        auto vec = [&](const TVal& v, double* o, size_t n, const char* k) { if (v.kind != 'a' || v.a.size() != n) { char b[96]; snprintf(b, sizeof b, "%s: %d numbers in brackets are needed", k, (int)n); say(v.line, b); return false; } for (size_t q = 0; q < n; q++) { if (v.a[q].kind != 'n' || fabs(v.a[q].n) > 200) { say(v.line, std::string(k) + ": not a number, or over 200 m"); return false; } o[q] = v.a[q].n; } return true; };
        auto v3 = [&](const char* k, double* o, bool must) { const TVal* v = get(k, 'a'); if (!v) { if (must) say(t.line, "[[" + t.name + "]] needs " + k); return false; } return vec(*v, o, 3, k); };
        if (t.name == "piece") {
            AddPiece p; p.id = idOf("id", true); p.title = txt("title", p.id, 60); p.kg = num("kg", 0, 0, 100000); p.reach = num("reach", 2.5, 0.3, 8); p.same = (int)num("same", 1, 1, 4); if (p.same == 3) say(t.line, "same has to be 1, 2 or 4"), p.same = 1; if (!p.id.compare(0, 4, "stl_")) say(t.line, "ids that begin with stl_ are the kit's own");
            if (const TVal* v = get("ends", 'a')) { if (v->a.empty() || v->a.size() > 4) say(v->line, "ends: 1 to 4 of them"); else for (auto& q : v->a) { std::array<double, 3> w; if (vec(q, w.data(), 3, "ends")) p.ends.push_back(w); } }
            if (const TVal* v = get("eyes", 'a')) { if (v->a.size() != 2) say(v->line, "eyes: two of them"); else for (auto& q : v->a) { std::array<double, 3> w; if (vec(q, w.data(), 3, "eyes")) p.eyes.push_back(w); } }
            if (const TVal* v = get("corners", 'a')) for (auto& q : v->a) { std::array<double, 4> w; if (vec(q, w.data(), 4, "corners")) { if (w[0] < 0 || w[0] >= std::max<size_t>(1, p.ends.size()) || w[0] != floor(w[0])) say(q.line, "corners: the first number is the end, from 0"); else p.corners.push_back(w); } }
            if (const TVal* v = get("box", 'a')) { std::vector<TVal> L; if (v->a.size() == 2 && v->a[0].kind == 'a' && !v->a[0].a.empty() && v->a[0].a[0].kind == 'n') L.push_back(*v); else L = v->a; if (L.empty() || L.size() > 24) say(v->line, "box: 1 to 24 of them"); else for (auto& q : L) { std::array<double, 6> w; if (q.kind != 'a' || q.a.size() != 2) { say(q.line, "box: a low and a high corner, [[x, y, z], [x, y, z]]"); break; } if (!vec(q.a[0], &w[0], 3, "box") || !vec(q.a[1], &w[3], 3, "box")) break; for (int e = 0; e < 3; e++) if (w[e] > w[e + 3]) std::swap(w[e], w[e + 3]); p.boxes.push_back(w); } }
            else say(t.line, p.id + ": no box, so it is hard to pick by looking at it");
            for (auto& q : A.pieces) if (q.id == p.id) say(t.line, p.id + " stands there twice"); if (addIdOk(p.id) && p.id.compare(0, 4, "stl_") && std::none_of(A.pieces.begin(), A.pieces.end(), [&](const AddPiece& q) { return q.id == p.id; })) A.pieces.push_back(p);
        } else if (t.name == "place") {
            AddPlace p; p.piece = idOf("piece", true); p.on = idOf("on", true); p.also = idOf("also", false); p.at[0] = p.at[1] = p.at[2] = 0; const double up[3] = { 0, 0.3, 0 }; memcpy(p.off, up, sizeof up); memset(p.alsoAt, 0, sizeof p.alsoAt); const bool is = v3("at", p.at, true); v3("comes_off", p.off, false); p.turn = num("turn", 0, -360, 360) / 57.29577951308232; if (const TVal* v = get("bolted", 'b')) p.bolted = v->n != 0; else p.bolted = true;
            if (!p.also.empty()) v3("also_at", p.alsoAt, true); else if (t.v.count("also_at")) say(t.line, "also_at without also"), used.insert("also_at"); if (is && addIdOk(p.piece) && addIdOk(p.on) && (p.also.empty() || addIdOk(p.also))) A.places.push_back(p);
        } else if (t.name == "machine") {
            AddMachine m; m.id = idOf("id", true); m.title = txt("title", m.id, 60); m.uses = num("uses", 0, 0, 1000); m.makes = num("makes", 0, 0, 1000); m.pay = num("pay", 0, -10000, 10000); m.loud = num("loud", 1, 0, 2); m.sound = txt("sound", "", 60); m.cable[0] = m.cable[2] = 0; m.cable[1] = 3; v3("cable", m.cable, false); const TVal* w = get("waits", 'b'); m.waits = w && w->n != 0;
            const std::string l = txt("line", "low", 10); m.volt = l == "medium" ? 1 : l == "high" ? 2 : 0; if (l != "low" && l != "medium" && l != "high") say(t.line, "line has to be \"low\", \"medium\" or \"high\""); if (!m.sound.compare(0, 2, "./")) m.sound = pack + m.sound.substr(1); if ((m.uses > 0) == (m.makes > 0)) say(t.line, m.id + ": either uses or makes, in MW"); else if (!m.id.compare(0, 4, "stl_")) say(t.line, "the kit's own pieces keep their own numbers"); else if (addIdOk(m.id)) A.machines.push_back(m);
        } else say(t.line, "[[" + t.name + "]] is not known: piece, place or machine");
        if (A.wrong.size() == before) for (auto& q : t.v) if (!used.count(q.first)) say(q.second.line, "\"" + q.first + "\" is not known in [[" + t.name + "]]");
    }
    return A;
}
// ---- where mods are: <game>\mods\<name>, and unpacked from a zip <game>\mods\.unpacked\<zip>\...\<name>
struct PackAt { std::string name; std::wstring dir; };
#ifndef STL_NO_FILES
static bool isFile_(const std::wstring& p) { const DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
static std::vector<std::wstring> dirsIn(const std::wstring& p) { std::vector<std::wstring> o; WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((p + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return o; do if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && f.cFileName[0] != L'.' && f.cFileName[0] != L'_') o.push_back(f.cFileName); while (o.size() < 2000 && FindNextFileW(h, &f)); FindClose(h); return o; }
static std::string plain_(const std::wstring& w) { std::string s; for (wchar_t c : w) s += c < 128 ? (char)c : '?'; return s; }
static void unpackedIn(const std::wstring& p, const std::wstring& name, int deep, std::vector<PackAt>* o) { if (isFile_(p + L"\\mod.toml") || isFile_(p + L"\\steel_addon.toml")) { o->push_back({ plain_(name), p }); return; } if (deep < 4) for (auto& d : dirsIn(p)) unpackedIn(p + L"\\" + d, d, deep + 1, o); }
static std::vector<PackAt> PacksNow() {
    std::vector<PackAt> o; wchar_t b[MAX_PATH]; const DWORD n = GetModuleFileNameW(NULL, b, MAX_PATH); if (!n || n >= MAX_PATH) return o; std::wstring g = b; const size_t c = g.find_last_of(L"\\/"); if (c == std::wstring::npos) return o; g = g.substr(0, c) + L"\\mods";
    for (auto& d : dirsIn(g)) o.push_back({ plain_(d), g + L"\\" + d }); const size_t own = o.size(); std::vector<PackAt> z; for (auto& d : dirsIn(g + L"\\.unpacked")) unpackedIn(g + L"\\.unpacked\\" + d, d, 0, &z); for (auto& q : z) { bool is = false; for (size_t k = 0; k < own; k++) is |= !_stricmp(o[k].name.c_str(), q.name.c_str()); if (!is) o.push_back(q); }      // a folder beats a zip
    return o;
}
static std::string fileText(const std::wstring& p, size_t most) { std::string s; if (!isFile_(p)) return s; FILE* f = _wfopen(p.c_str(), L"rb"); if (!f) return s; fseek(f, 0, SEEK_END); const long z = ftell(f); fseek(f, 0, SEEK_SET); if (z > 0 && (size_t)z <= most) { s.resize(z); s.resize(fread(&s[0], 1, z, f)); } fclose(f); return s; }
[[maybe_unused]] static std::wstring PackDir(const std::string& name) { for (auto& p : PacksNow()) if (!_stricmp(p.name.c_str(), name.c_str())) return p.dir; return L""; }
static std::vector<std::pair<std::string, std::string>> AddonFiles() { std::vector<std::pair<std::string, std::string>> o; for (auto& p : PacksNow()) { const std::string s = fileText(p.dir + L"\\steel_addon.toml", 512 * 1024); if (!s.empty()) o.push_back({ p.name, s }); } return o; }
#else
static std::vector<std::pair<std::string, std::string>> AddonFiles() { std::vector<std::pair<std::string, std::string>> o; const char* e = getenv("STL_ADDON"); if (!e) return o; std::string l = e; size_t a = 0; while (a < l.size()) { size_t z = l.find(':', a); if (z == std::string::npos) z = l.size(); const std::string f = l.substr(a, z - a); a = z + 1; std::string s; if (FILE* t = fopen(f.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, t)) > 0) s.append(b, n); fclose(t); } const size_t q = f.rfind('/'), r = q == std::string::npos || !q ? std::string::npos : f.rfind('/', q - 1); o.push_back({ r == std::string::npos ? f : f.substr(r + 1, q - r - 1), s }); } return o; }
#endif
static void AddonsLoad() {                                     // fills addons and addIds; the rows go into the tables of each DLL after it
    addons.clear(); addIds.clear(); auto F = AddonFiles(); std::sort(F.begin(), F.end()); std::map<std::string, std::string> whose; size_t places = 0;
    for (auto& f : F) { if (addons.size() >= 64) break; Addon A = AddonRead(f.first, f.second);
        for (size_t k = 0; k < A.pieces.size();) { auto w = whose.find(A.pieces[k].id); if (w != whose.end()) { A.wrong.push_back(A.pieces[k].id + " is already a piece of " + w->second); A.pieces.erase(A.pieces.begin() + k); } else whose[A.pieces[k].id] = f.first, k++; }
        if (places + A.places.size() > 4000) { A.wrong.push_back("too many places, together with the other add-ons"); A.places.resize(4000 - places); } places += A.places.size(); addons.push_back(A); }
    // a piece that has a place needs its row: without one it is taken as it is, with one bolt in its middle
    for (auto& a : addons) { std::set<std::string> seen_; for (auto& p : a.places) for (const std::string* s : { &p.piece }) if (s->compare(0, 4, "stl_") && !whose.count(*s) && seen_.insert(*s).second) { AddPiece q; q.id = q.title = *s; q.kg = 0; q.reach = 2.5; q.same = 1; a.pieces.push_back(q); whose[*s] = a.pack; a.wrong.push_back(*s + " has a [[place]] but no [[piece]]"); } }
    for (auto& w : whose) addIds.push_back(w.first); std::sort(addIds.begin(), addIds.end());
}
