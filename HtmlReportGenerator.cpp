#include "HtmlReportGenerator.h"
#include <ctime>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <sstream>

bool HtmlReportGenerator::GenerateReport(
    const std::string& ciphertext,
    const std::string& crib,
    const std::vector<AlgorithmResult>& results,
    const std::string& filename)
{
    std::ofstream html(filename, std::ios::out | std::ios::binary);
    if (!html.is_open()) {
        return false;
    }

    // UTF-8 BOM
    html << "\xEF\xBB\xBF";

    WriteHeader(html);

    html << "<body>\n";
    html << "<div class='container'>\n";

    html << "<h1>Enigma Cracking Algorithms Comparison Report</h1>\n";

    html << "<div class='info-box'>\n";
    html << "<strong>Test date and time:</strong> " << GetCurrentDateTime() << "<br>\n";
    html << "<strong>Ciphertext:</strong> <code>" << ciphertext << "</code> "
        << "(length: " << ciphertext.size() << ")<br>\n";
    html << "<strong>Crib:</strong> <code>" << crib << "</code> "
        << "(length: " << crib.size() << ")<br>\n";
    html << "</div>\n";

    WriteStatistics(html, results);

    html << "<h2>Comparison Results</h2>\n";
    WriteResultsTable(html, results);

    html << "<h2>Bombe Graph Visualization</h2>\n";
    WriteGraphSection(html, ciphertext, crib);

    WriteConclusion(html, results);

    html << "<h2>Found Keys</h2>\n";
    html << "<div class='key-box'>\n";
    for (size_t i = 0; i < results.size(); ++i) {
        html << "<h3>" << results[i].name << "</h3>\n";
        html << "<p><strong>Key:</strong> " << results[i].foundKey.ToString() << "</p>\n";
        html << "<p><strong>Decrypted text:</strong> <code>" << results[i].decryptedText << "</code></p>\n";
        if (i < results.size() - 1) {
            html << "<hr>\n";
        }
    }
    html << "</div>\n";

    WriteFooter(html);

    html << "</div>\n";
    html << "</body>\n";

    WriteScripts(html, results);

    html << "</html>\n";
    html.close();

    return true;
}

void HtmlReportGenerator::WriteHeader(std::ofstream& html)
{
    html << "<!DOCTYPE html>\n";
    html << "<html lang='en'>\n";
    html << "<head>\n";
    html << "<meta charset='UTF-8'>\n";
    html << "<meta name='viewport' content='width=device-width, initial-scale=1.0'>\n";
    html << "<title>Enigma Algorithms Comparison Report</title>\n";
    html << "<link rel='stylesheet' href='https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.0/css/all.min.css'>\n";
    html << "<style>\n";
    html << "* { margin:0; padding:0; box-sizing:border-box; }\n";
    html << "body { font-family:'Segoe UI',Tahoma,Geneva,Verdana,sans-serif; "
        << "background:linear-gradient(135deg,#1a2980,#26d0ce); color:#333; "
        << "line-height:1.6; padding:20px; min-height:100vh; }\n";
    html << ".container { max-width:1200px; margin:0 auto; background:rgba(255,255,255,0.95); "
        << "border-radius:20px; padding:30px; box-shadow:0 15px 35px rgba(0,0,0,0.2); }\n";
    html << "h1 { color:#2c3e50; text-align:center; margin-bottom:30px; padding-bottom:15px; "
        << "border-bottom:3px solid #3498db; font-size:2.5em; }\n";
    html << "h2 { color:#34495e; margin:30px 0 20px; padding-left:10px; border-left:5px solid #3498db; }\n";
    html << "h3 { color:#2c3e50; margin:20px 0 10px; }\n";
    html << ".info-box, .key-box { background:#f8f9fa; border-radius:10px; padding:20px; margin:20px 0; "
        << "border:1px solid #ddd; }\n";
    html << "table { width:100%; border-collapse:collapse; margin:25px 0; font-size:16px; }\n";
    html << "th, td { padding:12px 15px; text-align:left; border-bottom:1px solid #ddd; }\n";
    html << "th { background-color:#3498db; color:white; }\n";
    html << "tr:hover { background-color:#f5f5f5; }\n";
    html << ".graph-container { margin:30px 0; background:#f8f9fa; padding:20px; "
        << "border-radius:10px; border:1px solid #ddd; text-align:center; }\n";
    html << "</style>\n";
    html << "</head>\n";
}

void HtmlReportGenerator::WriteResultsTable(std::ofstream& html, const std::vector<AlgorithmResult>& results)
{
    html << "<table>\n<thead><tr>\n";
    html << "<th>Algorithm</th><th>Time (ms)</th><th>Keys Checked</th>"
        << "<th>Crib Found</th><th>Score</th><th>Status</th>\n";
    html << "</tr></thead>\n<tbody>\n";

    for (const auto& res : results) {
        html << "<tr>\n";
        html << "<td>" << res.name << "</td>\n";
        html << "<td>" << std::fixed << std::setprecision(1) << res.timeMs << "</td>\n";
        html << "<td>" << res.checkedKeys << "</td>\n";
        html << "<td>" << (res.foundCrib ? "Yes" : "No") << "</td>\n";
        html << "<td>" << std::fixed << std::setprecision(1) << res.score << "</td>\n";
        html << "<td>" << (res.status.empty() ? "—" : res.status) << "</td>\n";
        html << "</tr>\n";
    }

    html << "</tbody>\n</table>\n";
}

void HtmlReportGenerator::WriteStatistics(std::ofstream& html, const std::vector<AlgorithmResult>& results)
{
    if (results.empty()) return;

    double totalTime = 0, totalScore = 0;
    size_t totalKeys = 0, success = 0;

    for (const auto& r : results) {
        totalTime += r.timeMs;
        totalKeys += r.checkedKeys;
        totalScore += r.score;
        if (r.foundCrib) success++;
    }

    html << "<h2>Statistics</h2>\n<div class='info-box'>\n";
    html << "<strong>Average time:</strong> " << std::fixed << std::setprecision(1) << (totalTime / results.size()) << " ms<br>\n";
    html << "<strong>Average keys checked:</strong> " << (totalKeys / results.size()) << "<br>\n";
    html << "<strong>Average score:</strong> " << std::fixed << std::setprecision(1) << (totalScore / results.size()) << "<br>\n";
    html << "<strong>Successful runs (crib found):</strong> " << success << " / " << results.size() << "<br>\n";
    html << "</div>\n";
}

void HtmlReportGenerator::WriteGraphSection(std::ofstream& html,
    const std::string& ciphertext,
    const std::string& crib)
{
    html << "<div class='graph-container'>\n";
    html << "<h3>Bombe Menu Graph (Crib → Ciphertext connections)</h3>\n";

    html << "<svg id='bombe-svg' width='100%' height='600' viewBox='0 0 1000 600' "
        << "preserveAspectRatio='xMidYMid meet'></svg>\n";

    html << "<p style='margin-top:15px; font-style:italic;'>"
        << "Nodes = letters, directed edges = crib letter → ciphertext letter</p>\n";
    html << "</div>\n";

    // JavaScript для построения графа
    html << "<script>\n";
    html << "function buildBombeGraph() {\n";
    html << "  const svg = document.getElementById('bombe-svg');\n";
    html << "  const ns = 'http://www.w3.org/2000/svg';\n";
    html << "  svg.innerHTML = '';\n\n";

    html << "  const ct = '" << ciphertext << "';\n";
    html << "  const cr = '" << crib << "';\n";
    html << "  const pairs = [];\n";
    html << "  for (let i = 0; i < Math.min(ct.length, cr.length); i++) {\n";
    html << "    let a = cr[i].toUpperCase();\n";
    html << "    let b = ct[i].toUpperCase();\n";
    html << "    if (a >= 'A' && a <= 'Z' && b >= 'A' && b <= 'Z' && a !== b) {\n";
    html << "      pairs.push([a, b]);\n";
    html << "    }\n";
    html << "  }\n\n";

    html << "  const letters = new Set();\n";
    html << "  pairs.forEach(p => { letters.add(p[0]); letters.add(p[1]); });\n";
    html << "  const nodes = {};\n";
    html << "  const nodeList = Array.from(letters);\n";
    html << "  const radius = 220;\n";
    html << "  const cx = 500, cy = 300;\n";
    html << "  nodeList.forEach((letter, i) => {\n";
    html << "    const angle = (i / nodeList.length) * Math.PI * 2;\n";
    html << "    nodes[letter] = {\n";
    html << "      x: cx + radius * Math.cos(angle),\n";
    html << "      y: cy + radius * Math.sin(angle)\n";
    html << "    };\n";
    html << "  });\n\n";

    // Линии (рёбра)
    html << "  pairs.forEach(([from, to]) => {\n";
    html << "    if (nodes[from] && nodes[to]) {\n";
    html << "      const line = document.createElementNS(ns, 'line');\n";
    html << "      line.setAttribute('x1', nodes[from].x);\n";
    html << "      line.setAttribute('y1', nodes[from].y);\n";
    html << "      line.setAttribute('x2', nodes[to].x);\n";
    html << "      line.setAttribute('y2', nodes[to].y);\n";
    html << "      line.setAttribute('stroke', '#2980b9');\n";
    html << "      line.setAttribute('stroke-width', '2.5');\n";
    html << "      line.setAttribute('marker-end', 'url(#arrow)');\n";
    html << "      line.setAttribute('opacity', '0.85');\n";
    html << "      svg.appendChild(line);\n";
    html << "    }\n";
    html << "  });\n\n";

    // Узлы
    html << "  nodeList.forEach(letter => {\n";
    html << "    const {x, y} = nodes[letter];\n";
    html << "    const circle = document.createElementNS(ns, 'circle');\n";
    html << "    circle.setAttribute('cx', x);\n";
    html << "    circle.setAttribute('cy', y);\n";
    html << "    circle.setAttribute('r', '26');\n";
    html << "    circle.setAttribute('fill', '#ecf0f1');\n";
    html << "    circle.setAttribute('stroke', '#2c3e50');\n";
    html << "    circle.setAttribute('stroke-width', '2.5');\n";
    html << "    svg.appendChild(circle);\n";

    html << "    const text = document.createElementNS(ns, 'text');\n";
    html << "    text.setAttribute('x', x);\n";
    html << "    text.setAttribute('y', y + 8);\n";
    html << "    text.setAttribute('text-anchor', 'middle');\n";
    html << "    text.setAttribute('font-size', '20');\n";
    html << "    text.setAttribute('font-weight', 'bold');\n";
    html << "    text.setAttribute('fill', '#2c3e50');\n";
    html << "    text.textContent = letter;\n";
    html << "    svg.appendChild(text);\n";
    html << "  });\n\n";

    // Маркер стрелки
    html << "  const defs = document.createElementNS(ns, 'defs');\n";
    html << "  const marker = document.createElementNS(ns, 'marker');\n";
    html << "  marker.setAttribute('id', 'arrow');\n";
    html << "  marker.setAttribute('viewBox', '0 0 10 10');\n";
    html << "  marker.setAttribute('refX', '10');\n";
    html << "  marker.setAttribute('refY', '5');\n";
    html << "  marker.setAttribute('markerWidth', '8');\n";
    html << "  marker.setAttribute('markerHeight', '8');\n";
    html << "  marker.setAttribute('orient', 'auto');\n";
    html << "  const poly = document.createElementNS(ns, 'polygon');\n";
    html << "  poly.setAttribute('points', '0 0, 10 5, 0 10');\n";
    html << "  poly.setAttribute('fill', '#2980b9');\n";
    html << "  marker.appendChild(poly);\n";
    html << "  defs.appendChild(marker);\n";
    html << "  svg.appendChild(defs);\n";
    html << "}\n\n";

    html << "window.addEventListener('load', buildBombeGraph);\n";
    html << "</script>\n";
}

void HtmlReportGenerator::WriteConclusion(std::ofstream& html, const std::vector<AlgorithmResult>& results)
{
    html << "<h2>Conclusions</h2>\n";
    html << "<div class='info-box'>\n";
    html << "<p>This report compares different approaches to breaking Enigma encryption using crib-based methods.</p>\n";
    if (!results.empty()) {
        html << "<p>The best performing algorithm in this test was <strong>" << results[0].name << "</strong>.</p>\n";
    }
    html << "<p>Results depend on crib length, ciphertext quality and machine settings.</p>\n";
    html << "</div>\n";
}

void HtmlReportGenerator::WriteFooter(std::ofstream& html)
{
    html << "<footer style='text-align:center; margin-top:50px; color:#555; font-size:0.9em;'>\n";
    html << "<p>Generated by Enigma Cracker • " << GetCurrentDateTime() << "</p>\n";
    html << "</footer>\n";
}

void HtmlReportGenerator::WriteScripts(std::ofstream& html, const std::vector<AlgorithmResult>& /*results*/)
{
    html << "<script>\n";
    html << "// Additional scripts can be added here if needed\n";
    html << "</script>\n";
}

std::string HtmlReportGenerator::GetCurrentDateTime()
{
    time_t now = time(nullptr);
    struct tm timeinfo;

#ifdef _WIN32
    localtime_s(&timeinfo, &now);
#else
    localtime_r(&now, &timeinfo);
#endif

    char buffer[64];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return std::string(buffer);
}