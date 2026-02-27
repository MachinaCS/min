#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <algorithm>
#include <sstream>
#include <cctype>

#include <Windows.h>

// ============================================================
// ANSI escape codes do renderowania w terminalu
// ============================================================
namespace ANSI {
    const std::string RESET     = "\033[0m";
    const std::string BOLD      = "\033[1m";
    const std::string ITALIC    = "\033[3m";
    const std::string UNDERLINE = "\033[4m";
    const std::string DIM       = "\033[2m";

    // Kolory tekstu
    const std::string RED     = "\033[31m";
    const std::string GREEN   = "\033[32m";
    const std::string BLUE    = "\033[34m";
    const std::string CYAN    = "\033[36m";
    const std::string WHITE   = "\033[37m";
    const std::string DEFAULT = "\033[39m";

    // Kolory tła
    const std::string BG_GRAY  = "\033[100m";
}

// ============================================================
// COMPUTED STYLE
// Przechowuje ostateczne wartości CSS dla węzła
// ============================================================
struct Color {
    uint8_t r = 0, g = 0, b = 0, a = 255;

    // Konwersja na ANSI (prawdziwy kolor 24-bit)
    std::string to_ansi_fg() const {
        return "\033[38;2;" + std::to_string(r) + ";" +
               std::to_string(g) + ";" + std::to_string(b) + "m";
    }
    std::string to_ansi_bg() const {
        return "\033[48;2;" + std::to_string(r) + ";" +
               std::to_string(g) + ";" + std::to_string(b) + "m";
    }
};

enum class Display { Block, Inline, None };
enum class TextAlign { Left, Center, Right };
enum class FontWeight { Normal, Bold };

struct ComputedStyle {
    // Kolory
    Color color           = {0, 0, 0, 255};       // czarny tekst
    Color background      = {0, 0, 0, 0};          // transparent

    // Font
    float font_size       = 16.0f;                 // px
    FontWeight font_weight = FontWeight::Normal;
    bool font_italic      = false;

    // Tekst
    TextAlign text_align  = TextAlign::Left;
    bool underline        = false;

    // Box model (uproszczony)
    int margin_top        = 0;
    int margin_bottom     = 0;
    int padding_left      = 0;

    // Layout
    Display display       = Display::Block;

    // Opacity
    float opacity         = 1.0f;

    // Zbuduj string ANSI na podstawie stylu
    std::string build_ansi() const {
        std::string result = ANSI::RESET;
        if (font_weight == FontWeight::Bold) result += ANSI::BOLD;
        if (font_italic)                     result += ANSI::ITALIC;
        if (underline)                       result += ANSI::UNDERLINE;
        if (background.a > 0)                result += background.to_ansi_bg();
        result += color.to_ansi_fg();
        return result;
    }
};

// ============================================================
// DOM – węzły dokumentu
// ============================================================
enum class NodeType { Element, Text };

// Bazowa klasa węzła
class Node {
public:
    NodeType type;
    std::vector<std::unique_ptr<Node>> children;
    Node* parent = nullptr;
    ComputedStyle computed_style;

    explicit Node(NodeType t) : type(t) {}
    virtual ~Node() = default;

    void add_child(std::unique_ptr<Node> child) {
        child->parent = this;
        children.push_back(std::move(child));
    }
};

// Węzeł elementu (<p>, <h1>, <b> itd.)
class ElementNode : public Node {
public:
    std::string tag;
    std::unordered_map<std::string, std::string> attributes;

    explicit ElementNode(const std::string& t)
        : Node(NodeType::Element), tag(t) {}
};

// Węzeł tekstowy
class TextNode : public Node {
public:
    std::string text;

    explicit TextNode(const std::string& t)
        : Node(NodeType::Text), text(t) {}
};

// ============================================================
// PARSER HTML
// Tokenizuje HTML i buduje drzewo DOM
// ============================================================
class HTMLParser {
public:
    std::unique_ptr<ElementNode> parse(const std::string& html) {
        // Korzeń dokumentu
        auto root = std::make_unique<ElementNode>("document");
        pos_ = 0;
        html_ = html;

        parse_children(root.get());
        return root;
    }

private:
    std::string html_;
    size_t pos_ = 0;

    // Pomocnicze: pomiń białe znaki
    void skip_whitespace() {
        while (pos_ < html_.size() && std::isspace(html_[pos_]))
            ++pos_;
    }

    // Parsuj tekst do następnego '<'
    std::string parse_text() {
        std::string text;
        while (pos_ < html_.size() && html_[pos_] != '<') {
            text += html_[pos_++];
        }
        return text;
    }

    // Parsuj nazwę tagu/atrybutu
    std::string parse_name() {
        std::string name;
        while (pos_ < html_.size() &&
               (std::isalnum(html_[pos_]) || html_[pos_] == '-' || html_[pos_] == '_')) {
            name += std::tolower(html_[pos_++]);
        }
        return name;
    }

    // Parsuj wartość atrybutu (np. href="...")
    std::string parse_attr_value() {
        if (pos_ < html_.size() && html_[pos_] == '"') {
            ++pos_; // pomiń '"'
            std::string val;
            while (pos_ < html_.size() && html_[pos_] != '"')
                val += html_[pos_++];
            ++pos_; // pomiń '"'
            return val;
        }
        return parse_name();
    }

    // Parsuj tag: <tagname attr="val" ...>
    // Zwraca {tag, attributes, is_closing, is_self_closing}
    struct TagInfo {
        std::string tag;
        std::unordered_map<std::string, std::string> attributes;
        bool is_closing     = false;
        bool is_self_closing = false;
    };

    TagInfo parse_tag() {
        TagInfo info;
        ++pos_; // pomiń '<'

        if (pos_ < html_.size() && html_[pos_] == '/') {
            info.is_closing = true;
            ++pos_;
        }

        info.tag = parse_name();
        skip_whitespace();

        // Atrybuty
        while (pos_ < html_.size() && html_[pos_] != '>' && html_[pos_] != '/') {
            skip_whitespace();
            if (html_[pos_] == '>' || html_[pos_] == '/') break;

            std::string attr_name = parse_name();
            skip_whitespace();

            if (pos_ < html_.size() && html_[pos_] == '=') {
                ++pos_; // pomiń '='
                skip_whitespace();
                info.attributes[attr_name] = parse_attr_value();
            } else {
                info.attributes[attr_name] = "";
            }
            skip_whitespace();
        }

        if (pos_ < html_.size() && html_[pos_] == '/') {
            info.is_self_closing = true;
            ++pos_;
        }
        if (pos_ < html_.size() && html_[pos_] == '>')
            ++pos_; // pomiń '>'

        return info;
    }

    // Tagi które same się zamykają (void elements)
    bool is_void_element(const std::string& tag) {
        static const std::vector<std::string> voids = {
            "br", "hr", "img", "input", "meta", "link"
        };
        return std::find(voids.begin(), voids.end(), tag) != voids.end();
    }

    // Rekurencyjnie parsuj dzieci węzła
    void parse_children(ElementNode* parent) {
        while (pos_ < html_.size()) {
            if (html_[pos_] != '<') {
                // Węzeł tekstowy
                std::string text = parse_text();
                if (!text.empty()) {
                    // Usuń nadmiarowe whitespace
                    bool only_ws = std::all_of(text.begin(), text.end(), ::isspace);
                    if (!only_ws)
                        parent->add_child(std::make_unique<TextNode>(text));
                }
            } else {
                // Podgląd: czy to tag zamykający?
                size_t saved = pos_;
                TagInfo info = parse_tag();

                if (info.tag.empty()) continue;

                if (info.is_closing) {
                    // Wróć do rodzica
                    pos_ = saved; // cofnij parser
                    parse_tag(); // "zjedz" tag zamykający
                    return;
                }

                // Utwórz nowy element
                auto elem = std::make_unique<ElementNode>(info.tag);
                elem->attributes = info.attributes;

                if (!info.is_self_closing && !is_void_element(info.tag)) {
                    parse_children(elem.get());
                }

                parent->add_child(std::move(elem));
            }
        }
    }
};

// ============================================================
// STYLE RESOLVER
// Aplikuje domyślne style i "kaskadę" dla każdego węzła
// ============================================================
class StyleResolver {
public:
    void resolve(Node* node, ComputedStyle parent_style) {
        ComputedStyle style = inherit_from_parent(parent_style);

        if (node->type == NodeType::Element) {
            auto* elem = static_cast<ElementNode*>(node);
            apply_tag_defaults(elem->tag, style);
        }

        node->computed_style = style;

        // Rekurencyjnie przetwórz dzieci
        for (auto& child : node->children) {
            resolve(child.get(), style);
        }
    }

private:
    // Właściwości dziedziczone od rodzica
    ComputedStyle inherit_from_parent(const ComputedStyle& parent) {
        ComputedStyle s;
        s.color       = parent.color;
        s.font_size   = parent.font_size;
        s.font_weight = parent.font_weight;
        s.font_italic = parent.font_italic;
        s.text_align  = parent.text_align;
        // margin, padding, background NIE dziedziczą
        return s;
    }

    // Domyślne style przeglądarki dla tagów
    void apply_tag_defaults(const std::string& tag, ComputedStyle& s) {
        if (tag == "h1") {
            s.font_size   = 32.0f;
            s.font_weight = FontWeight::Bold;
            s.margin_top  = 1;
            s.margin_bottom = 1;
            s.underline   = true;
        }
        else if (tag == "h2") {
            s.font_size   = 24.0f;
            s.font_weight = FontWeight::Bold;
            s.margin_top  = 1;
            s.margin_bottom = 1;
        }
        else if (tag == "h3") {
            s.font_size   = 20.0f;
            s.font_weight = FontWeight::Bold;
        }
        else if (tag == "b" || tag == "strong") {
            s.font_weight = FontWeight::Bold;
        }
        else if (tag == "i" || tag == "em") {
            s.font_italic = true;
        }
        else if (tag == "u") {
            s.underline = true;
        }
        else if (tag == "a") {
            s.color     = {0, 100, 255, 255}; // niebieski
            s.underline = true;
            s.display   = Display::Inline;
        }
        else if (tag == "code") {
            s.background    = {40, 40, 40, 255};
            s.color         = {0, 255, 150, 255}; // zielony
            s.padding_left  = 1;
            s.display       = Display::Inline;
        }
        else if (tag == "blockquote") {
            s.color        = {150, 150, 150, 255}; // szary
            s.padding_left = 4;
            s.font_italic  = true;
        }
        else if (tag == "p") {
            s.margin_top    = 0;
            s.margin_bottom = 1;
            s.display       = Display::Block;
        }
        else if (tag == "ul" || tag == "ol") {
            s.margin_top    = 0;
            s.margin_bottom = 1;
        }
        else if (tag == "li") {
            s.padding_left = 2;
            s.display      = Display::Block;
        }
        else if (tag == "hr") {
            s.display = Display::Block;
        }
    }
};

// ============================================================
// RENDERER
// Przechodzi drzewo DOM i wypisuje do terminala
// ============================================================
class TerminalRenderer {
public:
    explicit TerminalRenderer(int width = 80) : width_(width) {}

    void render(const Node* node) {
        render_node(node, 0);
        std::cout << ANSI::RESET << std::endl;
    }

private:
    int width_;
    int list_counter_ = 0;
    bool in_ol_ = false;

    void render_node(const Node* node, int depth) {
        if (node->type == NodeType::Text) {
            const auto* text = static_cast<const TextNode*>(node);
            std::cout << node->computed_style.build_ansi()
                      << text->text
                      << ANSI::RESET;
            return;
        }

        const auto* elem = static_cast<const ElementNode*>(node);
        const auto& s    = elem->computed_style;

        // Obsługa konkretnych tagów
        if (elem->tag == "document") {
            for (auto& child : elem->children)
                render_node(child.get(), depth);
            return;
        }

        if (elem->tag == "br") { std::cout << "\n"; return; }
        if (elem->tag == "hr") {
            std::cout << "\n" << ANSI::DIM
                      << std::string(width_, '-')
                      << ANSI::RESET << "\n";
            return;
        }

        // Marginesy górne
        for (int i = 0; i < s.margin_top; ++i) std::cout << "\n";

        // Wcięcie (padding left)
        std::string indent(s.padding_left, ' ');

        // Specjalne renderowanie dla list
        if (elem->tag == "ul") {
            std::cout << indent;
            for (auto& child : elem->children)
                render_list_item(child.get(), false, 0);
            for (int i = 0; i < s.margin_bottom; ++i) std::cout << "\n";
            return;
        }

        if (elem->tag == "ol") {
            int counter = 1;
            for (auto& child : elem->children)
                render_list_item(child.get(), true, counter++);
            for (int i = 0; i < s.margin_bottom; ++i) std::cout << "\n";
            return;
        }

        // Wypisz styl
        std::cout << s.build_ansi() << indent;

        // Renderuj dzieci
        for (auto& child : elem->children)
            render_node(child.get(), depth + 1);

        std::cout << ANSI::RESET;

        // Nowa linia dla block elements
        if (s.display == Display::Block) {
            std::cout << "\n";
        }

        // Marginesy dolne
        for (int i = 0; i < s.margin_bottom; ++i) std::cout << "\n";
    }

    void render_list_item(const Node* node, bool ordered, int index) {
        if (node->type != NodeType::Element) return;
        const auto* elem = static_cast<const ElementNode*>(node);
        if (elem->tag != "li") return;

        const auto& s = elem->computed_style;
        std::string indent(s.padding_left, ' ');
        std::string bullet = ordered
            ? (std::to_string(index) + ". ")
            : "• ";

        std::cout << s.build_ansi() << indent << bullet;

        for (auto& child : elem->children)
            render_node(child.get(), 0);

        std::cout << ANSI::RESET << "\n";
    }
};

// ============================================================
// DEBUG: Wypisz drzewo DOM (opcjonalnie)
// ============================================================
void print_dom_tree(const Node* node, int depth = 0) {
    std::string indent(depth * 2, ' ');
    if (node->type == NodeType::Text) {
        const auto* t = static_cast<const TextNode*>(node);
        std::cout << indent << ANSI::DIM << "[text]: \"" << t->text << "\"" << ANSI::RESET << "\n";
    } else {
        const auto* e = static_cast<const ElementNode*>(node);
        std::cout << indent << ANSI::CYAN << "<" << e->tag;
        for (auto& [k, v] : e->attributes)
            std::cout << " " << k << "=\"" << v << "\"";
        std::cout << ">" << ANSI::RESET << "\n";
        for (auto& child : e->children)
            print_dom_tree(child.get(), depth + 1);
    }
}

// ============================================================
// MAIN – demo silnika
// ============================================================
int main() {
    SetConsoleOutputCP(CP_UTF8);
    const std::string html = R"(
<h1>Mój silnik HTML w C++</h1>
<p>To jest <b>pogrubiony</b> tekst i <i>kursywa</i> w jednym akapicie.</p>
<p>Możemy też użyć <u>podkreślenia</u> oraz <b><i>pogrubionej kursywy</i></b>.</p>

<h2>Kod i linki</h2>
<p>Oto przykład kodu inline: <code>int x = 42;</code> w zdaniu.</p>
<p>Sprawdź dokumentację na <a href="https://cppreference.com">cppreference.com</a>.</p>

<h2>Lista funkcji silnika</h2>
<ul>
    <li>Parser HTML z obsługą atrybutów</li>
    <li>Drzewo DOM (ElementNode, TextNode)</li>
    <li>ComputedStyle z dziedziczeniem</li>
    <li>Renderer terminalowy z ANSI</li>
</ul>

<h2>Kolejność nauki</h2>
<ol>
    <li>Zrozum drzewo DOM</li>
    <li>Naucz się CSS kaskady</li>
    <li>Dodaj layout (box model)</li>
    <li>Renderuj na ekran (SDL2)</li>
</ol>

<h3>Cytat</h3>
<blockquote>Każda przeglądarka zaczęła od prostego parsera HTML.</blockquote>

<hr>
<p>Koniec dokumentu. Silnik działa poprawnie!</p>
)";

    std::cout << "\n=== DRZEWO DOM ===\n\n";

    // 1. Parsowanie HTML → drzewo DOM
    HTMLParser parser;
    auto dom = parser.parse(html);

    // 2. Wypisz drzewo (debug)
    print_dom_tree(dom.get());

    std::cout << "\n=== RENDER ===\n\n";

    // 3. Oblicz style (Style Resolution)
    StyleResolver resolver;
    ComputedStyle root_style;
    resolver.resolve(dom.get(), root_style);

    // 4. Renderuj do terminala
    TerminalRenderer renderer(80);
    renderer.render(dom.get());

    return 0;
}