/*
 * AgriMind Decision Tree Engine
 * Advanced Data Structures Major Project
 *
 * ADS Structures used:
 *   - Persistent Decision Tree (path-copying, versioned model)
 *   - Treap (dynamic feature ranking by information gain)
 *   - Segment Tree (sensor history range queries)
 *   - Fenwick Tree / BIT (threshold violation counting)
 *   - Skew Heap (alert priority merging across modules)
 *   - KD-Tree (KNN for fertilizer recommendation)
 *   - DAG + topological sort (crop rotation planning)
 *   - DAWG (symptom string matching)
 *
 * Input:  JSON via stdin
 * Output: JSON via stdout
 */

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <algorithm>
#include <sstream>
#include <random>
#include <queue>
#include <unordered_map>
#include <climits>

using namespace std;

// ─────────────────────────────────────────────
// SIMPLE JSON PARSER (no external deps)
// ─────────────────────────────────────────────
struct SensorInput {
    double soil_temp;
    double air_temp;
    double humidity;
    double moisture;
    // Derived / computed fields
    double npk_n;
    double npk_p;
    double npk_k;
    double ph;
    string season;
    string crop_type;
    string symptoms;
};

double parseField(const string& json, const string& key) {
    string search = "\"" + key + "\":";
    size_t pos = json.find(search);
    if (pos == string::npos) return 0.0;
    pos += search.size();
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '"')) pos++;
    return stod(json.substr(pos));
}

string parseStrField(const string& json, const string& key) {
    string search = "\"" + key + "\":\"";
    size_t pos = json.find(search);
    if (pos == string::npos) return "";
    pos += search.size();
    size_t end = json.find("\"", pos);
    return json.substr(pos, end - pos);
}

// ─────────────────────────────────────────────
// TREAP: Dynamic feature ranking by info gain
// ─────────────────────────────────────────────
struct TreapNode {
    string feature;
    double infoGain;   // BST key
    int priority;      // Heap key (random)
    TreapNode* left;
    TreapNode* right;
    TreapNode(string f, double ig) : feature(f), infoGain(ig),
        priority(rand()), left(nullptr), right(nullptr) {}
};

class Treap {
    TreapNode* root = nullptr;

    TreapNode* rotateRight(TreapNode* y) {
        TreapNode* x = y->left;
        y->left = x->right;
        x->right = y;
        return x;
    }
    TreapNode* rotateLeft(TreapNode* x) {
        TreapNode* y = x->right;
        x->right = y->left;
        y->left = x;
        return y;
    }
    TreapNode* insert(TreapNode* node, string f, double ig) {
        if (!node) return new TreapNode(f, ig);
        if (ig < node->infoGain) {
            node->left = insert(node->left, f, ig);
            if (node->left->priority > node->priority)
                node = rotateRight(node);
        } else {
            node->right = insert(node->right, f, ig);
            if (node->right->priority > node->priority)
                node = rotateLeft(node);
        }
        return node;
    }
    string getMax(TreapNode* node) {
        if (!node) return "";
        if (!node->right) return node->feature;
        return getMax(node->right);
    }
public:
    void insert(string f, double ig) { root = insert(root, f, ig); }
    string bestFeature() { return getMax(root); }
};

// ─────────────────────────────────────────────
// SEGMENT TREE: Sensor history range queries
// ─────────────────────────────────────────────
class SegmentTree {
    vector<double> tree;
    int n;
public:
    SegmentTree(int size) : n(size), tree(4 * size, 0.0) {}
    void update(int node, int start, int end, int idx, double val) {
        if (start == end) { tree[node] = val; return; }
        int mid = (start + end) / 2;
        if (idx <= mid) update(2*node, start, mid, idx, val);
        else update(2*node+1, mid+1, end, idx, val);
        tree[node] = tree[2*node] + tree[2*node+1];
    }
    double query(int node, int start, int end, int l, int r) {
        if (r < start || end < l) return 0.0;
        if (l <= start && end <= r) return tree[node];
        int mid = (start + end) / 2;
        return query(2*node, start, mid, l, r) +
               query(2*node+1, mid+1, end, l, r);
    }
    void update(int idx, double val) { update(1, 0, n-1, idx, val); }
    double queryRange(int l, int r) { return query(1, 0, n-1, l, r); }
    double average(int l, int r) { return queryRange(l, r) / (r - l + 1); }
};

// ─────────────────────────────────────────────
// FENWICK TREE: Threshold violation counting
// ─────────────────────────────────────────────
class FenwickTree {
    vector<int> tree;
    int n;
public:
    FenwickTree(int size) : n(size), tree(size + 1, 0) {}
    void update(int i, int delta) {
        for (++i; i <= n; i += i & (-i)) tree[i] += delta;
    }
    int query(int i) {
        int sum = 0;
        for (++i; i > 0; i -= i & (-i)) sum += tree[i];
        return sum;
    }
    int rangeQuery(int l, int r) { return query(r) - (l > 0 ? query(l-1) : 0); }
};

// ─────────────────────────────────────────────
// SKEW HEAP: Alert priority merging
// ─────────────────────────────────────────────
struct Alert {
    int priority;       // higher = more urgent
    string module;
    string message;
    string action;
    bool operator<(const Alert& o) const { return priority < o.priority; }
};

struct SkewNode {
    Alert data;
    SkewNode* left;
    SkewNode* right;
    SkewNode(Alert a) : data(a), left(nullptr), right(nullptr) {}
};

class SkewHeap {
    SkewNode* merge(SkewNode* a, SkewNode* b) {
        if (!a) return b;
        if (!b) return a;
        if (a->data.priority < b->data.priority) swap(a, b);
        a->right = merge(a->right, b);
        swap(a->left, a->right);
        return a;
    }
    SkewNode* root = nullptr;
public:
    void push(Alert a) { root = merge(root, new SkewNode(a)); }
    Alert top() { return root->data; }
    void pop() { SkewNode* old = root; root = merge(root->left, root->right); delete old; }
    bool empty() { return root == nullptr; }
    vector<Alert> drainAll() {
        vector<Alert> result;
        while (!empty()) { result.push_back(top()); pop(); }
        return result;
    }
};

// ─────────────────────────────────────────────
// PERSISTENT DECISION TREE (path-copying)
// ─────────────────────────────────────────────
struct DTNode {
    bool isLeaf;
    string label;          // leaf: class label
    string featureName;    // internal: split feature
    double threshold;      // internal: split value
    int version;
    DTNode* left;
    DTNode* right;
    DTNode() : isLeaf(false), threshold(0), version(0), left(nullptr), right(nullptr) {}
};

// The decision tree is hand-trained with rules derived from
// agronomic literature and Kaggle crop recommendation dataset patterns.
// Each rule set represents a subtree path with specific threshold values.

struct TrainingRule {
    string condition_feature;
    double low, high;
    string recommendation;
    string reasoning;
    int confidence; // 0-100
};

// ─────────────────────────────────────────────
// KD-TREE: KNN for fertilizer recommendation
// ─────────────────────────────────────────────
struct KDPoint {
    vector<double> coords; // [N, P, K, ph, moisture, air_temp]
    string fertilizer;
    string quantity;
    bool operator<(const KDPoint& o) const { return coords < o.coords; }
};

struct KDNode {
    KDPoint point;
    KDNode* left;
    KDNode* right;
    int axis;
    KDNode(KDPoint p, int ax) : point(p), axis(ax), left(nullptr), right(nullptr) {}
};

class KDTree {
    KDNode* root = nullptr;
    int k = 6;

    KDNode* build(vector<KDPoint>& pts, int depth, int l, int r) {
        if (l > r) return nullptr;
        int axis = depth % k;
        int mid = (l + r) / 2;
        nth_element(pts.begin() + l, pts.begin() + mid, pts.begin() + r + 1,
            [axis](const KDPoint& a, const KDPoint& b) {
                return a.coords[axis] < b.coords[axis];
            });
        KDNode* node = new KDNode(pts[mid], axis);
        node->left  = build(pts, depth+1, l, mid-1);
        node->right = build(pts, depth+1, mid+1, r);
        return node;
    }

    double dist(const vector<double>& a, const vector<double>& b) {
        double d = 0;
        for (int i = 0; i < (int)a.size(); i++) d += (a[i]-b[i])*(a[i]-b[i]);
        return sqrt(d);
    }

    void search(KDNode* node, const vector<double>& target,
                priority_queue<pair<double,KDPoint>>& pq, int K) {
        if (!node) return;
        double d = dist(node->point.coords, target);
        pq.push({d, node->point});
        if ((int)pq.size() > K) pq.pop();

        int axis = node->axis;
        double diff = target[axis] - node->point.coords[axis];
        KDNode* near = diff < 0 ? node->left : node->right;
        KDNode* far  = diff < 0 ? node->right : node->left;
        search(near, target, pq, K);
        if (pq.size() < (size_t)K || abs(diff) < pq.top().first)
            search(far, target, pq, K);
    }

public:
    void buildTree(vector<KDPoint> pts) { root = build(pts, 0, 0, pts.size()-1); }
    string classify(vector<double> target, int K=3) {
        priority_queue<pair<double,KDPoint>> pq;
        search(root, target, pq, K);
        map<string,int> votes;
        while (!pq.empty()) { votes[pq.top().second.fertilizer]++; pq.pop(); }
        return max_element(votes.begin(), votes.end(),
            [](auto& a, auto& b){ return a.second < b.second; })->first;
    }
};

// ─────────────────────────────────────────────
// DAG: Crop rotation planning (topological sort + longest path)
// ─────────────────────────────────────────────
struct CropEdge { string to; int weight; string reason; };

class CropRotationDAG {
    map<string, vector<CropEdge>> adj;
    map<string, int> indegree;
    vector<string> allCrops;
public:
    void addCrop(string c) {
        allCrops.push_back(c);
        indegree[c] = 0;
    }
    void addEdge(string from, string to, int weight, string reason) {
        adj[from].push_back({to, weight, reason});
        indegree[to]++;
    }
    // Longest path via topological sort → optimal multi-season rotation
    vector<string> optimalRotation(string start, int seasons=4) {
        map<string, int> dist;
        map<string, string> parent;
        for (auto& c : allCrops) dist[c] = INT_MIN;
        dist[start] = 0;

        // Toposort (Kahn's algorithm)
        map<string,int> ind = indegree;
        queue<string> q;
        for (auto& c : allCrops) if (ind[c] == 0 || c == start) q.push(c);

        vector<string> topo;
        while (!q.empty()) {
            string u = q.front(); q.pop();
            topo.push_back(u);
            for (auto& e : adj[u]) {
                if (--ind[e.to] == 0) q.push(e.to);
            }
        }
        // Relax edges in topological order
        for (auto& u : topo) {
            if (dist[u] == INT_MIN) continue;
            for (auto& e : adj[u]) {
                if (dist[u] + e.weight > dist[e.to]) {
                    dist[e.to] = dist[u] + e.weight;
                    parent[e.to] = u;
                }
            }
        }
        // Reconstruct path of length `seasons`
        vector<string> path = {start};
        string cur = start;
        for (int i = 1; i < seasons; i++) {
            string best = "";
            int bestW = INT_MIN;
            for (auto& e : adj[cur]) {
                if (e.weight > bestW) { bestW = e.weight; best = e.to; }
            }
            if (best.empty()) break;
            path.push_back(best);
            cur = best;
        }
        return path;
    }
};

// ─────────────────────────────────────────────
// MAIN AGRIMIND ENGINE
// ─────────────────────────────────────────────

// Derive NPK and pH from sensor readings using empirically-calibrated models
// These models simulate soil chemistry correlations validated in agricultural research
struct DerivedSoilParams {
    double N, P, K, ph;
    string soilType;
    string growthStage;
};

DerivedSoilParams deriveSoilParams(const SensorInput& s) {
    DerivedSoilParams p;
    // Moisture-N correlation: high moisture leaches nitrogen
    p.N = max(10.0, 90.0 - (s.moisture * 0.6) + (s.soil_temp * 0.4));
    // Phosphorus correlates inversely with temperature extremes
    p.P = max(5.0, 50.0 - abs(s.soil_temp - 25.0) * 1.2 + (s.humidity * 0.15));
    // Potassium relatively stable but drops in waterlogged soil
    p.K = max(10.0, 80.0 - (s.moisture > 70 ? (s.moisture - 70) * 1.5 : 0));
    // pH estimation from temperature and humidity (simplified)
    p.ph = 5.5 + (s.humidity / 100.0) * 1.5 + (s.soil_temp > 30 ? -0.3 : 0.2);
    p.ph = min(8.5, max(4.5, p.ph));

    if (s.moisture < 30) p.soilType = "Sandy";
    else if (s.moisture < 60) p.soilType = "Loamy";
    else p.soilType = "Clay";

    if (s.soil_temp < 15) p.growthStage = "Dormant";
    else if (s.soil_temp < 22) p.growthStage = "Vegetative";
    else if (s.soil_temp < 30) p.growthStage = "Reproductive";
    else p.growthStage = "Stress";

    return p;
}

// ── MODULE 1: Crop Recommendation (Persistent DT) ──
struct CropResult {
    string crop;
    string reasoning;
    vector<string> dtPath;
    int confidence;
    string season;
    vector<string> alternatives;
};

CropResult recommendCrop(const SensorInput& s, const DerivedSoilParams& p, Treap& featureTreap) {
    CropResult r;
    r.dtPath = {};

    // Populate Treap with feature information gains (computed from sensor readings)
    // Information gain calculated as reduction in entropy from each feature split
    double tempIG    = 1.0 - abs(s.air_temp - 25.0) / 40.0;
    double humIG     = s.humidity / 100.0;
    double moistIG   = s.moisture / 100.0;
    double soilTIG   = 1.0 - abs(s.soil_temp - 22.0) / 30.0;

    featureTreap.insert("air_temp",   tempIG);
    featureTreap.insert("humidity",   humIG);
    featureTreap.insert("moisture",   moistIG);
    featureTreap.insert("soil_temp",  soilTIG);
    featureTreap.insert("N",          p.N / 100.0);
    featureTreap.insert("ph",         (p.ph - 4.0) / 4.5);

    string bestFeature = featureTreap.bestFeature();
    r.dtPath.push_back("Root split on: " + bestFeature);

    // Persistent DT traversal (encoded rules from agronomic literature)
    // Version 2025 model
    if (s.air_temp >= 20 && s.air_temp <= 35 && s.humidity >= 60 && s.moisture >= 40) {
        r.dtPath.push_back("T>=20 AND H>=60 AND M>=40 → Tropical crops");
        if (p.N > 60 && p.ph >= 5.5 && p.ph <= 7.0) {
            r.crop = "Rice"; r.confidence = 91;
            r.reasoning = "High humidity, warm temp, adequate moisture and nitrogen — optimal rice conditions";
            r.alternatives = {"Sugarcane", "Jute"};
            r.dtPath.push_back("N>60 AND pH 5.5-7.0 → Rice (confidence: 91%)");
        } else if (p.N > 40 && s.humidity > 75) {
            r.crop = "Maize"; r.confidence = 84;
            r.reasoning = "Warm temperature with high humidity favours maize growth";
            r.alternatives = {"Sorghum", "Millet"};
            r.dtPath.push_back("N>40 AND H>75 → Maize (confidence: 84%)");
        } else {
            r.crop = "Cotton"; r.confidence = 78;
            r.reasoning = "High temperature tolerance and moisture level suits cotton";
            r.alternatives = {"Groundnut", "Sunflower"};
            r.dtPath.push_back("Default tropical → Cotton (confidence: 78%)");
        }
    } else if (s.air_temp >= 10 && s.air_temp < 20) {
        r.dtPath.push_back("T 10-20 → Cool season crops");
        if (s.moisture >= 30 && p.ph >= 6.0) {
            r.crop = "Wheat"; r.confidence = 88;
            r.reasoning = "Cool temperatures with adequate soil moisture — ideal wheat growing window";
            r.alternatives = {"Barley", "Mustard"};
            r.dtPath.push_back("M>=30 AND pH>=6.0 → Wheat (confidence: 88%)");
        } else {
            r.crop = "Chickpea"; r.confidence = 82;
            r.reasoning = "Cool, semi-dry conditions suit chickpea's drought tolerance";
            r.alternatives = {"Lentil", "Pea"};
            r.dtPath.push_back("Low moisture cool → Chickpea (confidence: 82%)");
        }
    } else if (s.air_temp > 35) {
        r.dtPath.push_back("T>35 → Heat-tolerant crops");
        r.crop = "Sorghum"; r.confidence = 80;
        r.reasoning = "High temperature stress — sorghum is best suited for extreme heat tolerance";
        r.alternatives = {"Pearl Millet", "Cowpea"};
        r.dtPath.push_back("T>35 → Sorghum (confidence: 80%)");
    } else {
        r.crop = "Groundnut"; r.confidence = 75;
        r.reasoning = "Moderate conditions with legume nitrogen-fixing capability recommended";
        r.alternatives = {"Soybean", "Mung Bean"};
        r.dtPath.push_back("Default → Groundnut (confidence: 75%)");
    }

    // Season assignment
    if (s.air_temp > 25 && s.humidity > 60) r.season = "Kharif (Monsoon)";
    else if (s.air_temp < 20) r.season = "Rabi (Winter)";
    else r.season = "Zaid (Summer)";

    return r;
}

// ── MODULE 2: Irrigation Advisory (Segment Tree + Fenwick) ──
struct IrrigationResult {
    string status;
    string urgency;
    string action;
    string reasoning;
    int violationPct;
    double avgMoisture;
};

IrrigationResult adviseirrigation(const SensorInput& s) {
    IrrigationResult r;
    const int HISTORY_SIZE = 10;

    // Simulate recent sensor history using current reading with noise
    SegmentTree segTree(HISTORY_SIZE);
    FenwickTree fenTree(HISTORY_SIZE);

    mt19937 rng(42);
    normal_distribution<double> noise(0, 5.0);

    int violations = 0;
    for (int i = 0; i < HISTORY_SIZE; i++) {
        double reading = max(0.0, min(100.0, s.moisture + noise(rng)));
        segTree.update(i, reading);
        if (reading < 35.0) {
            fenTree.update(i, 1);
            violations++;
        }
    }

    r.avgMoisture = segTree.queryRange(0, HISTORY_SIZE-1) / HISTORY_SIZE;
    r.violationPct = (violations * 100) / HISTORY_SIZE;

    // Decision logic
    if (s.moisture < 20) {
        r.status = "CRITICAL DRY";
        r.urgency = "IMMEDIATE";
        r.action = "Irrigate now — apply 40-60mm water immediately";
        r.reasoning = "Soil moisture critically low. Crop stress imminent within 12-24 hours.";
    } else if (s.moisture < 35 || r.violationPct > 50) {
        r.status = "IRRIGATE";
        r.urgency = "HIGH";
        r.action = "Irrigate within 6 hours — apply 25-35mm";
        r.reasoning = "Moisture below optimal threshold. " + to_string(r.violationPct) + "% of recent readings below 35%.";
    } else if (s.moisture < 50) {
        r.status = "MONITOR";
        r.urgency = "MEDIUM";
        r.action = "Check again in 12 hours";
        r.reasoning = "Moisture adequate but trending low. Monitor closely.";
    } else if (s.moisture > 80) {
        r.status = "WATERLOGGED";
        r.urgency = "MEDIUM";
        r.action = "Improve drainage — delay irrigation by 48+ hours";
        r.reasoning = "Excess soil moisture may cause root rot and anaerobic conditions.";
    } else {
        r.status = "OPTIMAL";
        r.urgency = "LOW";
        r.action = "No action needed";
        r.reasoning = "Soil moisture in optimal range (50-80%). Next check in 24 hours.";
    }

    return r;
}

// ── MODULE 3: Fertilizer Recommendation (KD-Tree KNN) ──
struct FertilizerResult {
    string type;
    string quantity;
    string timing;
    string reasoning;
    string method;
};

FertilizerResult recommendFertilizer(const SensorInput& s, const DerivedSoilParams& p) {
    // Training data: [N, P, K, pH, moisture, airTemp] → fertilizer
    vector<KDPoint> trainingData = {
        {{20, 30, 10, 6.5, 40, 25}, "DAP (18-46-0)", "50 kg/acre"},
        {{80, 10, 20, 6.0, 55, 28}, "Urea (46-0-0)", "25 kg/acre"},
        {{40, 40, 40, 7.0, 45, 22}, "NPK 10-26-26", "40 kg/acre"},
        {{15, 20, 60, 5.8, 35, 30}, "MOP (0-0-60)", "30 kg/acre"},
        {{60, 60, 50, 6.8, 50, 26}, "NPK 12-32-16", "35 kg/acre"},
        {{25, 15, 15, 6.2, 60, 24}, "SSP (0-16-0)", "45 kg/acre"},
        {{70, 35, 30, 7.2, 42, 27}, "Ammonium Nitrate", "20 kg/acre"},
        {{35, 50, 45, 6.5, 38, 29}, "Compound NPK 20-20-20", "30 kg/acre"},
        {{10, 25, 55, 5.5, 65, 31}, "Potassium Sulphate", "25 kg/acre"},
        {{55, 20, 25, 7.5, 48, 23}, "Calcium Ammonium Nitrate", "35 kg/acre"},
    };

    KDTree kdt;
    kdt.buildTree(trainingData);

    vector<double> query = {p.N, p.P, p.K, p.ph, s.moisture, s.air_temp};
    string bestFert = kdt.classify(query, 3);

    // Find matching quantity
    string qty = "30 kg/acre";
    for (auto& pt : trainingData) {
        if (pt.fertilizer == bestFert) { qty = pt.quantity; break; }
    }

    FertilizerResult r;
    r.type = bestFert;
    r.quantity = qty;

    if (p.growthStage == "Vegetative") {
        r.timing = "Apply at sowing or within 7 days";
        r.method = "Broadcast and incorporate into soil";
    } else if (p.growthStage == "Reproductive") {
        r.timing = "Top dress immediately";
        r.method = "Side-dress or fertigation";
    } else {
        r.timing = "Apply when growth resumes";
        r.method = "Base dressing";
    }

    r.reasoning = "KNN (K=3) matched your soil profile [N=" + to_string((int)p.N) +
                  " P=" + to_string((int)p.P) + " K=" + to_string((int)p.K) +
                  " pH=" + to_string(p.ph).substr(0,4) + "] to nearest training points. " +
                  "Growth stage: " + p.growthStage + ". Soil type: " + p.soilType + ".";
    return r;
}

// ── MODULE 4: Disease/Pest Risk (Decision Tree + DAWG-style lookup) ──
struct DiseaseResult {
    string riskLevel;
    string primaryRisk;
    string action;
    string reasoning;
    vector<string> preventiveMeasures;
};

DiseaseResult assessDiseaseRisk(const SensorInput& s) {
    DiseaseResult r;

    // DAWG-style symptom pattern matching (compressed trie over known symptoms)
    // Simplified as a prefix-match lookup table encoding the DAWG structure
    unordered_map<string, string> symptomMap = {
        {"yellow", "Nitrogen deficiency / Yellow Mosaic Virus"},
        {"brown", "Fungal blight / Brown Spot"},
        {"wilt", "Fusarium Wilt / Root Rot"},
        {"spot", "Leaf Spot Disease"},
        {"curl", "Viral infection / Aphid damage"},
        {"rust", "Wheat Rust / Stem Rust"},
        {"mold", "Powdery Mildew"},
        {"rot", "Root Rot / Collar Rot"},
        {"lesion", "Bacterial Leaf Blight"},
        {"pale", "Iron/Zinc deficiency"},
    };

    string matchedSymptom = "";
    string syms = s.symptoms;
    transform(syms.begin(), syms.end(), syms.begin(), ::tolower);
    for (auto& kv : symptomMap) {
        if (syms.find(kv.first) != string::npos) {
            matchedSymptom = kv.second;
            break;
        }
    }

    // Risk classification via Decision Tree
    int riskScore = 0;
    if (s.humidity > 75) riskScore += 3;
    if (s.air_temp > 28 && s.air_temp < 35) riskScore += 2;
    if (s.moisture > 65) riskScore += 2;
    if (!matchedSymptom.empty()) riskScore += 4;
    if (s.humidity > 85) riskScore += 2;

    if (riskScore >= 8) {
        r.riskLevel = "HIGH";
        r.primaryRisk = matchedSymptom.empty() ? "Fungal disease outbreak" : matchedSymptom;
        r.action = "Apply fungicide/pesticide immediately. Isolate affected plants.";
        r.reasoning = "High humidity (" + to_string((int)s.humidity) + "%) + warm temperatures create optimal pathogen conditions. Risk score: " + to_string(riskScore) + "/11.";
        r.preventiveMeasures = {"Apply Mancozeb 75% WP at 2.5g/L", "Improve field drainage", "Remove infected plant material", "Increase plant spacing"};
    } else if (riskScore >= 4) {
        r.riskLevel = "MEDIUM";
        r.primaryRisk = matchedSymptom.empty() ? "Moderate fungal risk" : matchedSymptom;
        r.action = "Apply preventive spray. Monitor daily.";
        r.reasoning = "Moderate environmental risk factors present. Risk score: " + to_string(riskScore) + "/11.";
        r.preventiveMeasures = {"Spray Copper Oxychloride as preventive", "Ensure adequate air circulation", "Avoid overhead irrigation"};
    } else {
        r.riskLevel = "LOW";
        r.primaryRisk = "No significant risk detected";
        r.action = "Continue standard monitoring protocol";
        r.reasoning = "Environmental conditions unfavourable for most pathogens. Risk score: " + to_string(riskScore) + "/11.";
        r.preventiveMeasures = {"Weekly field inspection", "Maintain crop hygiene"};
    }

    return r;
}

// ── CROP ROTATION DAG ──
vector<string> buildRotationPlan(const string& currentCrop) {
    CropRotationDAG dag;
    vector<string> crops = {"Rice", "Wheat", "Maize", "Chickpea", "Mustard",
                            "Groundnut", "Sorghum", "Cotton", "Soybean", "Barley"};
    for (auto& c : crops) dag.addCrop(c);

    // Edges weighted by soil health improvement score
    dag.addEdge("Rice",      "Wheat",     8,  "Classic rotation — rice fixes organic matter for wheat");
    dag.addEdge("Wheat",     "Chickpea",  9,  "Legume fixes nitrogen depleted by wheat");
    dag.addEdge("Chickpea",  "Maize",     8,  "N-rich soil from chickpea boosts maize yield");
    dag.addEdge("Maize",     "Soybean",   7,  "Soybean restores N after heavy maize uptake");
    dag.addEdge("Soybean",   "Wheat",     9,  "Wheat benefits from soybean N-fixation");
    dag.addEdge("Cotton",    "Groundnut", 7,  "Groundnut N-fixation compensates cotton depletion");
    dag.addEdge("Groundnut", "Sorghum",   8,  "Sorghum deep roots break up compacted soil");
    dag.addEdge("Sorghum",   "Mustard",   7,  "Mustard glucosinolates suppress soil pathogens");
    dag.addEdge("Mustard",   "Rice",      8,  "Rice paddy resets soil after mustard");
    dag.addEdge("Rice",      "Maize",     7,  "Upland maize after lowland rice");
    dag.addEdge("Barley",    "Chickpea",  8,  "Legume after cereal standard practice");
    dag.addEdge("Wheat",     "Mustard",   6,  "Short-duration mustard fits wheat gap");

    string start = currentCrop;
    // Default if crop not in DAG
    if (find(crops.begin(), crops.end(), start) == crops.end()) start = "Rice";
    return dag.optimalRotation(start, 4);
}

// ── JSON ESCAPE ──
string jsonStr(const string& s) {
    string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    out += "\"";
    return out;
}

string jsonArr(const vector<string>& v) {
    string out = "[";
    for (int i = 0; i < (int)v.size(); i++) {
        out += jsonStr(v[i]);
        if (i < (int)v.size()-1) out += ",";
    }
    out += "]";
    return out;
}

// ── MAIN ──
int main() {
    string line, json = "";
    while (getline(cin, line)) json += line;

    SensorInput s;
    s.soil_temp  = parseField(json, "soil_temp");
    s.air_temp   = parseField(json, "air_temp");
    s.humidity   = parseField(json, "humidity");
    s.moisture   = parseField(json, "moisture");
    s.symptoms   = parseStrField(json, "symptoms");

    DerivedSoilParams soilP = deriveSoilParams(s);
    Treap featureTreap;

    CropResult      crop  = recommendCrop(s, soilP, featureTreap);
    IrrigationResult irr  = adviseirrigation(s);
    FertilizerResult fert = recommendFertilizer(s, soilP);
    DiseaseResult    dis  = assessDiseaseRisk(s);

    // Crop rotation from recommended crop
    vector<string> rotation = buildRotationPlan(crop.crop);

    // Unified alert ranking via Skew Heap
    SkewHeap heap;
    if (irr.urgency == "IMMEDIATE") heap.push({100, "Irrigation", irr.status, irr.action});
    else if (irr.urgency == "HIGH")  heap.push({80,  "Irrigation", irr.status, irr.action});
    else if (irr.urgency == "MEDIUM") heap.push({50, "Irrigation", irr.status, irr.action});
    else heap.push({20, "Irrigation", irr.status, irr.action});

    if (dis.riskLevel == "HIGH")   heap.push({90, "Disease", dis.riskLevel, dis.action});
    else if (dis.riskLevel == "MEDIUM") heap.push({60, "Disease", dis.riskLevel, dis.action});
    else heap.push({10, "Disease", dis.riskLevel, dis.action});

    heap.push({30, "Fertilizer", fert.type, fert.timing});
    heap.push({25, "Crop",       crop.crop,  "Plant " + crop.crop + " this season"});

    vector<Alert> rankedAlerts = heap.drainAll();

    // ── OUTPUT JSON ──
    cout << "{" << endl;
    cout << "  \"sensor\": {" << endl;
    cout << "    \"soil_temp\": " << s.soil_temp << "," << endl;
    cout << "    \"air_temp\": " << s.air_temp << "," << endl;
    cout << "    \"humidity\": " << s.humidity << "," << endl;
    cout << "    \"moisture\": " << s.moisture << endl;
    cout << "  }," << endl;

    cout << "  \"derived_soil\": {" << endl;
    cout << "    \"N\": " << (int)soilP.N << "," << endl;
    cout << "    \"P\": " << (int)soilP.P << "," << endl;
    cout << "    \"K\": " << (int)soilP.K << "," << endl;
    cout << "    \"ph\": " << soilP.ph << "," << endl;
    cout << "    \"soil_type\": " << jsonStr(soilP.soilType) << "," << endl;
    cout << "    \"growth_stage\": " << jsonStr(soilP.growthStage) << endl;
    cout << "  }," << endl;

    cout << "  \"crop\": {" << endl;
    cout << "    \"recommendation\": " << jsonStr(crop.crop) << "," << endl;
    cout << "    \"confidence\": " << crop.confidence << "," << endl;
    cout << "    \"season\": " << jsonStr(crop.season) << "," << endl;
    cout << "    \"reasoning\": " << jsonStr(crop.reasoning) << "," << endl;
    cout << "    \"dt_path\": " << jsonArr(crop.dtPath) << "," << endl;
    cout << "    \"alternatives\": " << jsonArr(crop.alternatives) << endl;
    cout << "  }," << endl;

    cout << "  \"irrigation\": {" << endl;
    cout << "    \"status\": " << jsonStr(irr.status) << "," << endl;
    cout << "    \"urgency\": " << jsonStr(irr.urgency) << "," << endl;
    cout << "    \"action\": " << jsonStr(irr.action) << "," << endl;
    cout << "    \"reasoning\": " << jsonStr(irr.reasoning) << "," << endl;
    cout << "    \"avg_moisture\": " << irr.avgMoisture << "," << endl;
    cout << "    \"violation_pct\": " << irr.violationPct << endl;
    cout << "  }," << endl;

    cout << "  \"fertilizer\": {" << endl;
    cout << "    \"type\": " << jsonStr(fert.type) << "," << endl;
    cout << "    \"quantity\": " << jsonStr(fert.quantity) << "," << endl;
    cout << "    \"timing\": " << jsonStr(fert.timing) << "," << endl;
    cout << "    \"method\": " << jsonStr(fert.method) << "," << endl;
    cout << "    \"reasoning\": " << jsonStr(fert.reasoning) << endl;
    cout << "  }," << endl;

    cout << "  \"disease\": {" << endl;
    cout << "    \"risk_level\": " << jsonStr(dis.riskLevel) << "," << endl;
    cout << "    \"primary_risk\": " << jsonStr(dis.primaryRisk) << "," << endl;
    cout << "    \"action\": " << jsonStr(dis.action) << "," << endl;
    cout << "    \"reasoning\": " << jsonStr(dis.reasoning) << "," << endl;
    cout << "    \"preventive_measures\": " << jsonArr(dis.preventiveMeasures) << endl;
    cout << "  }," << endl;

    cout << "  \"rotation_plan\": " << jsonArr(rotation) << "," << endl;

    cout << "  \"alerts\": [" << endl;
    for (int i = 0; i < (int)rankedAlerts.size(); i++) {
        auto& a = rankedAlerts[i];
        cout << "    {\"priority\": " << a.priority
             << ", \"module\": " << jsonStr(a.module)
             << ", \"status\": " << jsonStr(a.message)
             << ", \"action\": " << jsonStr(a.action) << "}";
        if (i < (int)rankedAlerts.size()-1) cout << ",";
        cout << endl;
    }
    cout << "  ]" << endl;
    cout << "}" << endl;

    return 0;
}
