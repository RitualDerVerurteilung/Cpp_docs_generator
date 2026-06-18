#include "utils/HtmlGenerator.h"
#include "utils/CoverageCalculator.h"
#include "utils/Logger.h"
#include <fstream>
#include <sstream>

// ---------------------------------------------------------------------------
// Вспомогательные функции
// ---------------------------------------------------------------------------

std::string HtmlGenerator::escapeHtml(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        switch (c) {
            case '&':  out += "&amp;";  break;
            case '<':  out += "&lt;";   break;
            case '>':  out += "&gt;";   break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&#39;";  break;
            default:   out += c;
        }
    }
    return out;
}

std::string HtmlGenerator::makeAnchor(const std::string& filename,
                                      const std::string& name) {
    return filename + "__" + name;
}

// ---------------------------------------------------------------------------
// Генерация HTML
// ---------------------------------------------------------------------------

void HtmlGenerator::generate(const ProjectModel& model,
                              const std::string& outputPath) {
    CoverageReport cov = CoverageCalculator::calculate(model);

    std::ofstream out(outputPath);
    if (!out.is_open()) {
        Logger::error("Cannot write to: " + outputPath);
        return;
    }

    // ---- CSS встроен прямо в файл ----------------------------------------
    out << R"(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>C++ Documentation</title>
<style>
  *, *::before, *::after { box-sizing: border-box; margin: 0; padding: 0; }

  body {
    font-family: 'Segoe UI', system-ui, sans-serif;
    background: #f4f6f9;
    color: #1e293b;
    display: flex;
    min-height: 100vh;
  }

  /* Боковая навигация */
  nav {
    width: 280px;
    min-width: 280px;
    background: #1e293b;
    color: #cbd5e1;
    padding: 24px 0;
    position: sticky;
    top: 0;
    height: 100vh;
    overflow-y: auto;
  }
  nav .nav-title {
    font-size: 1rem;
    font-weight: 700;
    color: #f8fafc;
    padding: 0 20px 16px;
    border-bottom: 1px solid #334155;
    letter-spacing: .05em;
    text-transform: uppercase;
  }
  nav .nav-file {
    padding: 10px 20px 4px;
    font-size: .75rem;
    font-weight: 600;
    color: #64748b;
    text-transform: uppercase;
    letter-spacing: .07em;
  }
  nav a {
    display: block;
    padding: 5px 20px 5px 28px;
    font-size: .85rem;
    color: #94a3b8;
    text-decoration: none;
    transition: background .15s, color .15s;
    border-left: 2px solid transparent;
  }
  nav a:hover, nav a.active {
    background: #0f172a;
    color: #38bdf8;
    border-left-color: #38bdf8;
  }
  nav a.cls-link { padding-left: 20px; color: #7dd3fc; }
  nav a.fn-link  { padding-left: 32px; font-size: .8rem; }

  /* Основной контент */
  main {
    flex: 1;
    padding: 32px 40px;
    max-width: 960px;
  }

  /* Шапка */
  .page-header {
    margin-bottom: 32px;
  }
  .page-header h1 {
    font-size: 2rem;
    font-weight: 800;
    color: #0f172a;
  }
  .page-header p { color: #64748b; margin-top: 4px; }

  /* Карточка покрытия */
  .coverage-card {
    background: #fff;
    border-radius: 12px;
    padding: 20px 24px;
    margin-bottom: 32px;
    box-shadow: 0 1px 4px rgba(0,0,0,.08);
    display: flex;
    align-items: center;
    gap: 24px;
    flex-wrap: wrap;
  }
  .coverage-badge {
    font-size: 2rem;
    font-weight: 800;
    min-width: 80px;
    text-align: center;
  }
  .coverage-badge.high   { color: #16a34a; }
  .coverage-badge.medium { color: #d97706; }
  .coverage-badge.low    { color: #dc2626; }
  .coverage-stats { display: flex; gap: 20px; flex-wrap: wrap; }
  .coverage-stat { text-align: center; }
  .coverage-stat .val { font-size: 1.25rem; font-weight: 700; color: #0f172a; }
  .coverage-stat .lbl { font-size: .75rem; color: #64748b; }

  /* Прогресс-бар */
  .progress-wrap { flex: 1; min-width: 200px; }
  .progress-label { font-size: .8rem; color: #64748b; margin-bottom: 6px; }
  .progress-bar {
    height: 10px; border-radius: 5px;
    background: #e2e8f0; overflow: hidden;
  }
  .progress-bar-fill {
    height: 100%; border-radius: 5px;
    background: linear-gradient(90deg, #38bdf8, #0ea5e9);
    transition: width .5s ease;
  }
  .progress-bar-fill.high   { background: linear-gradient(90deg, #4ade80, #16a34a); }
  .progress-bar-fill.medium { background: linear-gradient(90deg, #fbbf24, #d97706); }
  .progress-bar-fill.low    { background: linear-gradient(90deg, #f87171, #dc2626); }

  /* Секция файла */
  .file-section {
    background: #fff;
    border-radius: 12px;
    padding: 24px 28px;
    margin-bottom: 24px;
    box-shadow: 0 1px 4px rgba(0,0,0,.08);
  }
  .file-section h2 {
    font-size: 1.1rem;
    font-weight: 700;
    color: #0f172a;
    border-bottom: 2px solid #e2e8f0;
    padding-bottom: 10px;
    margin-bottom: 16px;
    display: flex;
    align-items: center;
    gap: 8px;
  }
  .tag {
    font-size: .65rem; font-weight: 600;
    padding: 2px 8px; border-radius: 4px;
    text-transform: uppercase; letter-spacing: .05em;
  }
  .tag-file  { background: #dbeafe; color: #1d4ed8; }
  .tag-class { background: #dcfce7; color: #166534; }
  .tag-fn    { background: #fef3c7; color: #92400e; }

  /* Карточка класса */
  .class-card {
    border: 1px solid #e2e8f0;
    border-radius: 8px;
    margin-bottom: 16px;
    overflow: hidden;
  }
  .class-card-header {
    background: #f8fafc;
    padding: 10px 16px;
    display: flex; align-items: center; gap: 8px;
  }
  .class-card-header h3 {
    font-size: .95rem; font-weight: 700; color: #0f172a;
  }
  .class-card-body { padding: 12px 16px; }

  /* Карточка функции */
  .fn-card {
    padding: 10px 0;
    border-bottom: 1px solid #f1f5f9;
    display: flex; flex-direction: column; gap: 3px;
  }
  .fn-card:last-child { border-bottom: none; }
  .fn-signature {
    font-family: 'Cascadia Code', 'Fira Code', 'Consolas', monospace;
    font-size: .82rem;
    color: #0f172a;
    background: #f1f5f9;
    border-radius: 4px;
    padding: 3px 8px;
    display: inline-block;
  }
  .fn-brief   { font-size: .85rem; color: #475569; margin-top: 2px; }
  .fn-details { font-size: .8rem;  color: #7387a5; }
  .undoc-badge {
    font-size: .68rem; padding: 1px 7px; border-radius: 10px;
    background: #fee2e2; color: #b91c1c; font-weight: 600;
  }
  .doc-badge {
    font-size: .68rem; padding: 1px 7px; border-radius: 10px;
    background: #dcfce7; color: #15803d; font-weight: 600;
  }

  /* Пустая секция */
  .empty-note { color: #94a3b8; font-size: .85rem; font-style: italic; }

  /* Скролл анкоры */
  [id] { scroll-margin-top: 20px; }
</style>
</head>
<body>
)";

    // ---- Боковая навигация -----------------------------------------------
    out << "<nav>\n";
    out << "  <div class=\"nav-title\">&#128196; Documentation</div>\n";

    for (const auto& file : model.files) {
        out << "  <div class=\"nav-file\">" << escapeHtml(file.name) << "</div>\n";
        for (const auto& cls : file.classes) {
            std::string anchor = makeAnchor(file.name, "cls_" + cls.name);
            out << "  <a class=\"cls-link\" href=\"#" << anchor << "\">"
                << "&#128196; " << escapeHtml(cls.name) << "</a>\n";
            for (const auto& m : cls.methods) {
                std::string manchor = makeAnchor(file.name, "m_" + cls.name + "_" + m.name);
                out << "  <a class=\"fn-link\" href=\"#" << manchor << "\">"
                    << "&#128312; " << escapeHtml(m.name) << "()</a>\n";
            }
        }
        for (const auto& fn : file.functions) {
            std::string fanchor = makeAnchor(file.name, "fn_" + fn.name);
            out << "  <a class=\"fn-link\" href=\"#" << fanchor << "\">"
                << "&#128312; " << escapeHtml(fn.name) << "()</a>\n";
        }
    }
    out << "</nav>\n";

    // ---- Основной контент ------------------------------------------------
    out << "<main>\n";

    // Заголовок страницы
    out << R"(  <div class="page-header">
    <h1>&#128196; C++ Project Documentation</h1>
    <p>Generated automatically by DocGenerator</p>
  </div>
)";

    // Карточка покрытия
    {
        std::string coverClass =
            cov.overallPercent >= 70 ? "high" :
            cov.overallPercent >= 40 ? "medium" : "low";

        std::ostringstream pct;
        pct.precision(1);
        pct << std::fixed << cov.overallPercent << "%";

        out << "  <div class=\"coverage-card\">\n";
        out << "    <div class=\"coverage-badge " << coverClass << "\">"
            << pct.str() << "</div>\n";
        out << "    <div class=\"coverage-stats\">\n";

        auto stat = [&](const std::string& label, int doc, int total) {
            out << "      <div class=\"coverage-stat\">\n";
            out << "        <div class=\"val\">" << doc << "/" << total << "</div>\n";
            out << "        <div class=\"lbl\">" << label << "</div>\n";
            out << "      </div>\n";
        };
        stat("Classes",   cov.docClasses,   cov.totalClasses);
        stat("Methods",   cov.docMethods,   cov.totalMethods);
        stat("Functions", cov.docFunctions, cov.totalFunctions);

        out << "    </div>\n";

        // Прогресс-бар
        int pctInt = static_cast<int>(cov.overallPercent);
        out << "    <div class=\"progress-wrap\">\n";
        out << "      <div class=\"progress-label\">Overall documentation coverage</div>\n";
        out << "      <div class=\"progress-bar\">\n";
        out << "        <div class=\"progress-bar-fill " << coverClass << "\" "
            << "style=\"width:" << pctInt << "%\"></div>\n";
        out << "      </div>\n";
        out << "    </div>\n";
        out << "  </div>\n\n";
    }

    // ---- Файлы -----------------------------------------------------------
    for (const auto& file : model.files) {
        out << "  <div class=\"file-section\">\n";
        out << "    <h2><span class=\"tag tag-file\">file</span> "
            << escapeHtml(file.name) << "</h2>\n";

        // Классы
        for (const auto& cls : file.classes) {
            std::string anchor = makeAnchor(file.name, "cls_" + cls.name);
            out << "    <div class=\"class-card\" id=\"" << anchor << "\">\n";
            out << "      <div class=\"class-card-header\">\n";
            out << "        <span class=\"tag tag-class\">class</span>\n";
            out << "        <h3>" << escapeHtml(cls.name) << "</h3>\n";
            if (cls.documented)
                out << "        <span class=\"doc-badge\">documented</span>\n";
            else
                out << "        <span class=\"undoc-badge\">undocumented</span>\n";
            out << "      </div>\n";
            out << "      <div class=\"class-card-body\">\n";

            if (cls.documented) {
                out << "        <div class=\"fn-brief\">"
                    << escapeHtml(cls.brief) << "</div>\n";
                if (!cls.details.empty()) {
                    out << "        <div class=\"fn-details\">"
                        << escapeHtml(cls.details) << "</div>\n";
                }
            }

            // Методы класса
            for (const auto& m : cls.methods) {
                std::string ma = makeAnchor(file.name, "m_" + cls.name + "_" + m.name);
                out << "        <div class=\"fn-card\" id=\"" << ma << "\">\n";
                out << "          <div>\n";
                out << "            <span class=\"fn-signature\">"
                    << escapeHtml(m.returnType) << " "
                    << escapeHtml(m.name) << "("
                    << escapeHtml(m.params) << ")"
                    << "</span>\n";
                if (m.documented)
                    out << "            <span class=\"doc-badge\">documented</span>\n";
                else
                    out << "            <span class=\"undoc-badge\">undocumented</span>\n";
                out << "          </div>\n";
                if (m.documented) {
                    out << "          <div class=\"fn-brief\">"
                        << escapeHtml(m.brief) << "</div>\n";
                    if (!m.details.empty()) {
                        out << "          <div class=\"fn-details\">"
                            << escapeHtml(m.details) << "</div>\n";
                    }
                }
                out << "        </div>\n";
            }

            if (cls.methods.empty()) {
                out << "        <p class=\"empty-note\">No methods found.</p>\n";
            }
            out << "      </div>\n";
            out << "    </div>\n";
        }

        // Свободные функции
        if (!file.functions.empty()) {
            out << "    <div class=\"class-card\">\n";
            out << "      <div class=\"class-card-header\">\n";
            out << "        <span class=\"tag tag-fn\">functions</span>\n";
            out << "        <h3>Free functions</h3>\n";
            out << "      </div>\n";
            out << "      <div class=\"class-card-body\">\n";
            for (const auto& fn : file.functions) {
                std::string fa = makeAnchor(file.name, "fn_" + fn.name);
                out << "        <div class=\"fn-card\" id=\"" << fa << "\">\n";
                out << "          <div>\n";
                out << "            <span class=\"fn-signature\">"
                    << escapeHtml(fn.returnType) << " "
                    << escapeHtml(fn.name) << "("
                    << escapeHtml(fn.params) << ")"
                    << "</span>\n";
                if (fn.documented)
                    out << "            <span class=\"doc-badge\">documented</span>\n";
                else
                    out << "            <span class=\"undoc-badge\">undocumented</span>\n";
                out << "          </div>\n";
                if (fn.documented) {
                    out << "          <div class=\"fn-brief\">"
                        << escapeHtml(fn.brief) << "</div>\n";
                    if (!fn.details.empty()) {
                        out << "          <div class=\"fn-details\">"
                            << escapeHtml(fn.details) << "</div>\n";
                    }
                }
                out << "        </div>\n";
            }
            out << "      </div>\n";
            out << "    </div>\n";
        }

        if (file.classes.empty() && file.functions.empty()) {
            out << "    <p class=\"empty-note\">No documented entities found in this file.</p>\n";
        }

        out << "  </div>\n\n";
    }

    if (model.files.empty()) {
        out << "  <p class=\"empty-note\">No source files were processed.</p>\n";
    }

    out << "</main>\n</body>\n</html>\n";
}
