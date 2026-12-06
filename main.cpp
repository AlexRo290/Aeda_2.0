#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <iomanip>
#include <cctype>

using Clock = std::chrono::high_resolution_clock;

// ============================================================================
// 1. LEXER / PREPROCESADOR DE CODIGO C++
// ============================================================================
class Lexer {
public:
    static std::string normalizarCodigo(const std::string& codigo) {
        std::string limpio;
        size_t n = codigo.size();
        bool bloqueComentario = false;
        bool lineaComentario = false;

        for (size_t i = 0; i < n; ++i) {
            if (bloqueComentario) {
                if (i + 1 < n && codigo[i] == '*' && codigo[i + 1] == '/') {
                    bloqueComentario = false;
                    ++i;
                }
                continue;
            }
            if (lineaComentario) {
                if (codigo[i] == '\n') lineaComentario = false;
                continue;
            }
            if (i + 1 < n && codigo[i] == '/' && codigo[i + 1] == '*') {
                bloqueComentario = true;
                ++i;
                continue;
            }
            if (i + 1 < n && codigo[i] == '/' && codigo[i + 1] == '/') {
                lineaComentario = true;
                ++i;
                continue;
            }
            if (!std::isspace(static_cast<unsigned char>(codigo[i]))) {
                limpio.push_back(codigo[i]);
            }
        }
        return limpio;
    }

    static std::vector<std::string> extraerTokens(const std::string& codigo) {
        std::vector<std::string> tokens;
        std::string actual;

        for (char c : codigo) {
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
                actual.push_back(c);
            } else {
                if (!actual.empty() && !std::isdigit(static_cast<unsigned char>(actual[0]))) {
                    tokens.push_back(actual);
                }
                actual.clear();
            }
        }
        if (!actual.empty() && !std::isdigit(static_cast<unsigned char>(actual[0]))) {
            tokens.push_back(actual);
        }
        return tokens;
    }
};

// ============================================================================
// 2. TRIE ESTANDAR (63 punteros por nodo: a-z, A-Z, 0-9, _)
// ============================================================================
constexpr int ALPHABET_SIZE = 63;

struct TrieNode {
    TrieNode* hijos[ALPHABET_SIZE];
    bool esFinPalabra;
    int frecuencia;

    TrieNode() : esFinPalabra(false), frecuencia(0) {
        for (int i = 0; i < ALPHABET_SIZE; ++i) hijos[i] = nullptr;
    }
};

class Trie {
private:
    TrieNode* raiz;
    size_t nodosCreados;

    int charAIndice(char c) const {
        if (c >= 'a' && c <= 'z') return c - 'a';
        if (c >= 'A' && c <= 'Z') return 26 + (c - 'A');
        if (c >= '0' && c <= '9') return 52 + (c - '0');
        if (c == '_') return 62;
        return -1;
    }

    char indiceAChar(int idx) const {
        if (idx < 26) return static_cast<char>('a' + idx);
        if (idx < 52) return static_cast<char>('A' + (idx - 26));
        if (idx < 62) return static_cast<char>('0' + (idx - 52));
        return '_';
    }

    void recolectarDFS(TrieNode* nodo, std::string& prefijo, std::vector<std::pair<std::string, int>>& res) const {
        if (!nodo) return;
        if (nodo->esFinPalabra) res.push_back({prefijo, nodo->frecuencia});
        for (int i = 0; i < ALPHABET_SIZE; ++i) {
            if (nodo->hijos[i]) {
                prefijo.push_back(indiceAChar(i));
                recolectarDFS(nodo->hijos[i], prefijo, res);
                prefijo.pop_back();
            }
        }
    }

    void liberarRec(TrieNode* nodo) {
        if (!nodo) return;
        for (int i = 0; i < ALPHABET_SIZE; ++i) liberarRec(nodo->hijos[i]);
        delete nodo;
    }

public:
    Trie() : nodosCreados(1) { raiz = new TrieNode(); }
    ~Trie() { liberarRec(raiz); }

    void insertar(const std::string& palabra) {
        TrieNode* actual = raiz;
        for (char c : palabra) {
            int idx = charAIndice(c);
            if (idx == -1) continue;
            if (!actual->hijos[idx]) {
                actual->hijos[idx] = new TrieNode();
                nodosCreados++;
            }
            actual = actual->hijos[idx];
        }
        actual->esFinPalabra = true;
        actual->frecuencia++;
    }

    std::vector<std::pair<std::string, int>> autocompletar(const std::string& prefijo) const {
        std::vector<std::pair<std::string, int>> res;
        TrieNode* actual = raiz;
        for (char c : prefijo) {
            int idx = charAIndice(c);
            if (idx == -1 || !actual->hijos[idx]) return res;
            actual = actual->hijos[idx];
        }
        std::string copia = prefijo;
        recolectarDFS(actual, copia, res);
        return res;
    }

    size_t obtenerNodos() const { return nodosCreados; }
    size_t obtenerMemoriaBytes() const { return nodosCreados * sizeof(TrieNode); }
};

// ============================================================================
// 3. ARBOL TERNARIO DE BUSQUEDA (TST - 3 punteros por nodo)
// ============================================================================
struct TSTNode {
    char dato;
    bool esFinPalabra;
    int frecuencia;
    TSTNode *izq, *centro, *der;

    TSTNode(char c) : dato(c), esFinPalabra(false), frecuencia(0), izq(nullptr), centro(nullptr), der(nullptr) {}
};

class TST {
private:
    TSTNode* raiz;
    size_t nodosCreados;

    TSTNode* insertarRec(TSTNode* nodo, const std::string& palabra, size_t idx) {
        char c = palabra[idx];
        if (!nodo) {
            nodo = new TSTNode(c);
            nodosCreados++;
        }
        if (c < nodo->dato) nodo->izq = insertarRec(nodo->izq, palabra, idx);
        else if (c > nodo->dato) nodo->der = insertarRec(nodo->der, palabra, idx);
        else {
            if (idx + 1 < palabra.size()) nodo->centro = insertarRec(nodo->centro, palabra, idx + 1);
            else {
                nodo->esFinPalabra = true;
                nodo->frecuencia++;
            }
        }
        return nodo;
    }

    TSTNode* buscarNodo(TSTNode* nodo, const std::string& prefijo, size_t idx) const {
        if (!nodo) return nullptr;
        char c = prefijo[idx];
        if (c < nodo->dato) return buscarNodo(nodo->izq, prefijo, idx);
        if (c > nodo->dato) return buscarNodo(nodo->der, prefijo, idx);
        if (idx + 1 == prefijo.size()) return nodo;
        return buscarNodo(nodo->centro, prefijo, idx + 1);
    }

    void recolectarRec(TSTNode* nodo, std::string& buffer, std::vector<std::pair<std::string, int>>& res) const {
        if (!nodo) return;
        recolectarRec(nodo->izq, buffer, res);
        buffer.push_back(nodo->dato);
        if (nodo->esFinPalabra) res.push_back({buffer, nodo->frecuencia});
        recolectarRec(nodo->centro, buffer, res);
        buffer.pop_back();
        recolectarRec(nodo->der, buffer, res);
    }

    void liberarRec(TSTNode* nodo) {
        if (!nodo) return;
        liberarRec(nodo->izq);
        liberarRec(nodo->centro);
        liberarRec(nodo->der);
        delete nodo;
    }

public:
    TST() : raiz(nullptr), nodosCreados(0) {}
    ~TST() { liberarRec(raiz); }

    void insertar(const std::string& palabra) {
        if (!palabra.empty()) raiz = insertarRec(raiz, palabra, 0);
    }

    std::vector<std::pair<std::string, int>> autocompletar(const std::string& prefijo) const {
        std::vector<std::pair<std::string, int>> res;
        if (prefijo.empty()) return res;
        TSTNode* nodoPrefijo = buscarNodo(raiz, prefijo, 0);
        if (!nodoPrefijo) return res;
        if (nodoPrefijo->esFinPalabra) res.push_back({prefijo, nodoPrefijo->frecuencia});
        std::string buffer = prefijo;
        recolectarRec(nodoPrefijo->centro, buffer, res);
        return res;
    }

    size_t obtenerNodos() const { return nodosCreados; }
    size_t obtenerMemoriaBytes() const { return nodosCreados * sizeof(TSTNode); }
};

// ============================================================================
// 4. ARBOL DE SUFIJOS GENERALIZADO (Deteccion de Plagio / LCS en O(N))
// ============================================================================
struct SuffixNode {
    int inicio;
    int* fin;
    SuffixNode* suffixLink;
    std::unordered_map<char, SuffixNode*> hijos;
    int indiceSufijo;

    SuffixNode(int ini, int* f, SuffixNode* link = nullptr)
        : inicio(ini), fin(f), suffixLink(link), indiceSufijo(-1) {}
    int longitudArista() const { return (*fin) - inicio + 1; }
};

class SuffixTree {
private:
    std::string texto;
    int longitudA;
    SuffixNode *raiz, *ultimoNodoNuevo, *nodoActivo;
    int aristaActiva, longitudActiva, sufijosPendientes, finHojaGlobal;
    int* finRaiz;
    size_t nodosCreados;

    bool caminarAbajo(SuffixNode* nodo) {
        if (longitudActiva >= nodo->longitudArista()) {
            aristaActiva += nodo->longitudArista();
            longitudActiva -= nodo->longitudArista();
            nodoActivo = nodo;
            return true;
        }
        return false;
    }

    void extenderUkkonen(int pos) {
        finHojaGlobal = pos;
        sufijosPendientes++;
        ultimoNodoNuevo = nullptr;

        while (sufijosPendientes > 0) {
            if (longitudActiva == 0) aristaActiva = pos;
            char charActual = texto[aristaActiva];
            auto it = nodoActivo->hijos.find(charActual);

            if (it == nodoActivo->hijos.end()) {
                nodoActivo->hijos[charActual] = new SuffixNode(pos, &finHojaGlobal, raiz);
                nodosCreados++;
                if (ultimoNodoNuevo) {
                    ultimoNodoNuevo->suffixLink = nodoActivo;
                    ultimoNodoNuevo = nullptr;
                }
            } else {
                SuffixNode* siguiente = it->second;
                if (caminarAbajo(siguiente)) continue;

                if (texto[siguiente->inicio + longitudActiva] == texto[pos]) {
                    if (ultimoNodoNuevo && nodoActivo != raiz) {
                        ultimoNodoNuevo->suffixLink = nodoActivo;
                        ultimoNodoNuevo = nullptr;
                    }
                    longitudActiva++;
                    break;
                }

                int* finDiv = new int(siguiente->inicio + longitudActiva - 1);
                SuffixNode* dividido = new SuffixNode(siguiente->inicio, finDiv, raiz);
                nodoActivo->hijos[charActual] = dividido;
                nodosCreados++;

                dividido->hijos[texto[pos]] = new SuffixNode(pos, &finHojaGlobal, raiz);
                nodosCreados++;

                siguiente->inicio += longitudActiva;
                dividido->hijos[texto[siguiente->inicio]] = siguiente;

                if (ultimoNodoNuevo) ultimoNodoNuevo->suffixLink = dividido;
                ultimoNodoNuevo = dividido;
            }

            sufijosPendientes--;
            if (nodoActivo == raiz && longitudActiva > 0) {
                longitudActiva--;
                aristaActiva = pos - sufijosPendientes + 1;
            } else if (nodoActivo != raiz) {
                nodoActivo = nodoActivo->suffixLink;
            }
        }
    }

    void asignarIndices(SuffixNode* nodo, int altura) {
        if (!nodo) return;
        if (nodo->hijos.empty()) {
            nodo->indiceSufijo = static_cast<int>(texto.size()) - altura;
            return;
        }
        for (auto& par : nodo->hijos) asignarIndices(par.second, altura + par.second->longitudArista());
    }

    int buscarLCSRec(SuffixNode* nodo, int altura, int& maxAltura, int& inicioLCS) const {
        if (!nodo) return 0;
        if (nodo->indiceSufijo != -1) {
            if (nodo->indiceSufijo < longitudA) return 1;
            if (nodo->indiceSufijo > longitudA) return 2;
            return 0;
        }
        int mascara = 0;
        for (auto& par : nodo->hijos) {
            mascara |= buscarLCSRec(par.second, altura + par.second->longitudArista(), maxAltura, inicioLCS);
        }
        if (mascara == 3 && altura > maxAltura && nodo != raiz) {
            maxAltura = altura;
            inicioLCS = (*nodo->fin) - altura + 1;
        }
        return mascara;
    }

    void liberarRec(SuffixNode* nodo) {
        if (!nodo) return;
        for (auto& par : nodo->hijos) liberarRec(par.second);
        if (nodo != raiz && nodo->fin != &finHojaGlobal) delete nodo->fin;
        delete nodo;
    }

public:
    SuffixTree(const std::string& codigoA, const std::string& codigoB) {
        longitudA = static_cast<int>(codigoA.size());
        texto = codigoA + "#" + codigoB + "$";
        finRaiz = new int(-1);
        raiz = new SuffixNode(-1, finRaiz);
        nodosCreados = 1;
        nodoActivo = raiz;
        aristaActiva = -1;
        longitudActiva = 0;
        sufijosPendientes = 0;
        finHojaGlobal = -1;

        for (int i = 0; i < static_cast<int>(texto.size()); ++i) extenderUkkonen(i);
        asignarIndices(raiz, 0);
    }

    ~SuffixTree() {
        liberarRec(raiz);
        delete finRaiz;
    }

    void analizarPlagio() const {
        int maxAltura = 0, inicioLCS = 0;
        buscarLCSRec(raiz, 0, maxAltura, inicioLCS);

        std::string lcs = (maxAltura > 0) ? texto.substr(inicioLCS, maxAltura) : "";
        size_t lenB = texto.size() - longitudA - 2;
        double similitud = (longitudA + lenB > 0)
            ? (2.0 * maxAltura / static_cast<double>(longitudA + lenB)) * 100.0
            : 0.0;

        std::cout << "Nodos creados en Suffix Tree : " << nodosCreados << "\n";
        std::cout << "Longitud LCS detectada       : " << maxAltura << " caracteres\n";
        std::cout << "Similitud estructural        : " << std::fixed << std::setprecision(2) << similitud << "%\n";
        std::cout << "Bloque plagiado exacto       : " << lcs << "\n";
    }
};

// ============================================================================
// MAIN: EJECUCION Y BENCHMARKING
// ============================================================================
int main() {
    std::string codigoA = R"(
        #include <iostream>
        using namespace std;
        int calcularFactorial(int numero_entrada) {
            int resultado_parcial = 1;
            for (int contador_ciclo = 1; contador_ciclo <= numero_entrada; ++contador_ciclo) {
                resultado_parcial *= contador_ciclo;
            }
            return resultado_parcial;
        }
        int main() {
            int valor_usuario = 5;
            cout << calcularFactorial(valor_usuario) << endl;
            return 0;
        }
    )";

    std::string codigoB = R"(
        #include <iostream>
        using namespace std;
        int factorial(int n) {
            int resultado_parcial = 1;
            for (int contador_ciclo = 1; contador_ciclo <= numero_entrada; ++contador_ciclo) {
                resultado_parcial *= contador_ciclo;
            }
            return resultado_parcial;
        }
        int main() {
            cout << factorial(6) << endl;
            return 0;
        }
    )";

    auto tokens = Lexer::extraerTokens(codigoA);
    auto tokensB = Lexer::extraerTokens(codigoB);
    tokens.insert(tokens.end(), tokensB.begin(), tokensB.end());

    Trie trie;
    TST tst;

    auto t1 = Clock::now();
    for (const auto& t : tokens) trie.insertar(t);
    auto t2 = Clock::now();

    auto t3 = Clock::now();
    for (const auto& t : tokens) tst.insertar(t);
    auto t4 = Clock::now();

    std::cout << "=== 1. AUTOCOMPLETADO DE IDENTIFICADORES (Prefijo: 'res') ===\n";
    for (const auto& item : tst.autocompletar("res")) {
        std::cout << "  -> " << item.first << " (frecuencia: " << item.second << ")\n";
    }

    std::cout << "\n=== 2. BENCHMARK TRIE vs TST ===\n";
    std::cout << "Tokens indexados : " << tokens.size() << "\n";
    std::cout << "Trie -> Nodos: " << trie.obtenerNodos()
              << " | Memoria Heap: " << trie.obtenerMemoriaBytes() << " Bytes"
              << " | Tiempo: " << std::chrono::duration<double, std::micro>(t2 - t1).count() << " us\n";
    std::cout << "TST  -> Nodos: " << tst.obtenerNodos()
              << " | Memoria Heap: " << tst.obtenerMemoriaBytes() << " Bytes"
              << " | Tiempo: " << std::chrono::duration<double, std::micro>(t4 - t3).count() << " us\n";

    std::cout << "\n=== 3. DETECCION DE PLAGIO (SUFFIX TREE GENERALIZADO) ===\n";
    std::string normA = Lexer::normalizarCodigo(codigoA);
    std::string normB = Lexer::normalizarCodigo(codigoB);
    SuffixTree st(normA, normB);
    st.analizarPlagio();

    return 0;
}