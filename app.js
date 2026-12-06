// ============================================================================
// Implementación en JavaScript para GitHub Pages:
// 1. Lexer (Preprocesador de código C++)
// 2. Trie Estándar (63 punteros por nodo)
// 3. Árbol Ternario de Búsqueda - TST (3 punteros por nodo)
// 4. Árbol de Sufijos Generalizado (Detección de plagio / LCS)
// ============================================================================

class Lexer {
    static normalizarCodigo(codigo) {
        // Elimina comentarios de bloque, comentarios de línea y espacios en blanco
        return codigo
            .replace(/\/\*[\s\S]*?\*\//g, "")
            .replace(/\/\/.*$/gm, "")
            .replace(/\s+/g, "");
    }

    static extraerTokens(codigo) {
        const sinComentarios = codigo
            .replace(/\/\*[\s\S]*?\*\//g, " ")
            .replace(/\/\/.*$/gm, " ");
        const matches = sinComentarios.match(/[a-zA-Z_][a-zA-Z0-9_]*/g);
        return matches ? matches : [];
    }
}

// ----------------------------------------------------------------------------
// 1. TRIE ESTÁNDAR (Alfabeto C++ de 63 caracteres: a-z, A-Z, 0-9, _)
// ----------------------------------------------------------------------------
class TrieNode {
    constructor() {
        this.hijos = new Array(63).fill(null);
        this.esFinPalabra = false;
        this.frecuencia = 0;
    }
}

class Trie {
    constructor() {
        this.raiz = new TrieNode();
        this.nodosCreados = 1;
    }

    charAIndice(c) {
        const code = c.charCodeAt(0);
        if (code >= 97 && code <= 122) return code - 97;          // a-z
        if (code >= 65 && code <= 90) return 26 + (code - 65);    // A-Z
        if (code >= 48 && code <= 57) return 52 + (code - 48);    // 0-9
        if (c === "_") return 62;
        return -1;
    }

    indiceAChar(idx) {
        if (idx < 26) return String.fromCharCode(97 + idx);
        if (idx < 52) return String.fromCharCode(65 + (idx - 26));
        if (idx < 62) return String.fromCharCode(48 + (idx - 52));
        return "_";
    }

    insertar(palabra) {
        let actual = this.raiz;
        for (const c of palabra) {
            const idx = this.charAIndice(c);
            if (idx === -1) continue;
            if (!actual.hijos[idx]) {
                actual.hijos[idx] = new TrieNode();
                this.nodosCreados++;
            }
            actual = actual.hijos[idx];
        }
        actual.esFinPalabra = true;
        actual.frecuencia++;
    }

    recolectarDFS(nodo, prefijo, resultados) {
        if (!nodo) return;
        if (nodo.esFinPalabra) {
            resultados.push({ palabra: prefijo, frecuencia: nodo.frecuencia });
        }
        for (let i = 0; i < 63; i++) {
            if (nodo.hijos[i]) {
                this.recolectarDFS(nodo.hijos[i], prefijo + this.indiceAChar(i), resultados);
            }
        }
    }

    autocompletar(prefijo) {
        const resultados = [];
        let actual = this.raiz;
        for (const c of prefijo) {
            const idx = this.charAIndice(c);
            if (idx === -1 || !actual.hijos[idx]) return resultados;
            actual = actual.hijos[idx];
        }
        this.recolectarDFS(actual, prefijo, resultados);
        return resultados;
    }

    obtenerMemoriaBytes() {
        // Equivalente C++: 63 punteros (8B c/u) + bool + int ≈ 512 bytes por nodo
        return this.nodosCreados * 512;
    }
}

// ----------------------------------------------------------------------------
// 2. ÁRBOL TERNARIO DE BÚSQUEDA (TST)
// ----------------------------------------------------------------------------
class TSTNode {
    constructor(dato) {
        this.dato = dato;
        this.esFinPalabra = false;
        this.frecuencia = 0;
        this.izq = null;
        this.centro = null;
        this.der = null;
    }
}

class TST {
    constructor() {
        this.raiz = null;
        this.nodosCreados = 0;
    }

    insertar(palabra) {
        if (!palabra) return;
        this.raiz = this._insertarRec(this.raiz, palabra, 0);
    }

    _insertarRec(nodo, palabra, idx) {
        const c = palabra[idx];
        if (!nodo) {
            nodo = new TSTNode(c);
            this.nodosCreados++;
        }
        if (c < nodo.dato) {
            nodo.izq = this._insertarRec(nodo.izq, palabra, idx);
        } else if (c > nodo.dato) {
            nodo.der = this._insertarRec(nodo.der, palabra, idx);
        } else {
            if (idx + 1 < palabra.length) {
                nodo.centro = this._insertarRec(nodo.centro, palabra, idx + 1);
            } else {
                nodo.esFinPalabra = true;
                nodo.frecuencia++;
            }
        }
        return nodo;
    }

    _buscarNodo(nodo, prefijo, idx) {
        if (!nodo) return null;
        const c = prefijo[idx];
        if (c < nodo.dato) return this._buscarNodo(nodo.izq, prefijo, idx);
        if (c > nodo.dato) return this._buscarNodo(nodo.der, prefijo, idx);
        if (idx + 1 === prefijo.length) return nodo;
        return this._buscarNodo(nodo.centro, prefijo, idx + 1);
    }

    _recolectarRec(nodo, buffer, resultados) {
        if (!nodo) return;
        this._recolectarRec(nodo.izq, buffer, resultados);
        const nuevoBuffer = buffer + nodo.dato;
        if (nodo.esFinPalabra) {
            resultados.push({ palabra: nuevoBuffer, frecuencia: nodo.frecuencia });
        }
        this._recolectarRec(nodo.centro, nuevoBuffer, resultados);
        this._recolectarRec(nodo.der, buffer, resultados);
    }

    autocompletar(prefijo) {
        const resultados = [];
        if (!prefijo) return resultados;
        const nodoPrefijo = this._buscarNodo(this.raiz, prefijo, 0);
        if (!nodoPrefijo) return resultados;

        if (nodoPrefijo.esFinPalabra) {
            resultados.push({ palabra: prefijo, frecuencia: nodoPrefijo.frecuencia });
        }
        this._recolectarRec(nodoPrefijo.centro, prefijo, resultados);
        return resultados;
    }

    obtenerMemoriaBytes() {
        // Equivalente C++: 3 punteros (8B c/u) + char + bool + int ≈ 32 bytes por nodo
        return this.nodosCreados * 32;
    }
}

// ----------------------------------------------------------------------------
// 3. ÁRBOL DE SUFIJOS GENERALIZADO (Detección de Plagio / LCS)
// ----------------------------------------------------------------------------
class SuffixNode {
    constructor(inicio, finObj, suffixLink = null) {
        this.inicio = inicio;
        this.finObj = finObj;
        this.suffixLink = suffixLink;
        this.hijos = new Map();
        this.indiceSufijo = -1;
    }

    longitudArista() {
        return this.finObj.val - this.inicio + 1;
    }
}

class GeneralizedSuffixTree {
    constructor(codigoA, codigoB) {
        this.longitudA = codigoA.length;
        this.texto = codigoA + "#" + codigoB + "$";
        this.finRaiz = { val: -1 };
        this.raiz = new SuffixNode(-1, this.finRaiz);
        this.nodosCreados = 1;

        this.nodoActivo = this.raiz;
        this.aristaActiva = -1;
        this.longitudActiva = 0;
        this.sufijosPendientes = 0;
        this.finHojaGlobal = { val: -1 };
        this.ultimoNodoNuevo = null;

        for (let i = 0; i < this.texto.length; i++) {
            this._extenderUkkonen(i);
        }
        this._asignarIndices(this.raiz, 0);
    }

    _caminarAbajo(nodo) {
        const len = nodo.longitudArista();
        if (this.longitudActiva >= len) {
            this.aristaActiva += len;
            this.longitudActiva -= len;
            this.nodoActivo = nodo;
            return true;
        }
        return false;
    }

    _extenderUkkonen(pos) {
        this.finHojaGlobal.val = pos;
        this.sufijosPendientes++;
        this.ultimoNodoNuevo = null;

        while (this.sufijosPendientes > 0) {
            if (this.longitudActiva === 0) {
                this.aristaActiva = pos;
            }
            const charActual = this.texto[this.aristaActiva];
            if (!this.nodoActivo.hijos.has(charActual)) {
                this.nodoActivo.hijos.set(charActual, new SuffixNode(pos, this.finHojaGlobal, this.raiz));
                this.nodosCreados++;

                if (this.ultimoNodoNuevo !== null) {
                    this.ultimoNodoNuevo.suffixLink = this.nodoActivo;
                    this.ultimoNodoNuevo = null;
                }
            } else {
                const siguiente = this.nodoActivo.hijos.get(charActual);
                if (this._caminarAbajo(siguiente)) continue;

                if (this.texto[siguiente.inicio + this.longitudActiva] === this.texto[pos]) {
                    if (this.ultimoNodoNuevo !== null && this.nodoActivo !== this.raiz) {
                        this.ultimoNodoNuevo.suffixLink = this.nodoActivo;
                        this.ultimoNodoNuevo = null;
                    }
                    this.longitudActiva++;
                    break;
                }

                const finDividido = { val: siguiente.inicio + this.longitudActiva - 1 };
                const dividido = new SuffixNode(siguiente.inicio, finDividido, this.raiz);
                this.nodoActivo.hijos.set(charActual, dividido);
                this.nodosCreados++;

                dividido.hijos.set(this.texto[pos], new SuffixNode(pos, this.finHojaGlobal, this.raiz));
                this.nodosCreados++;

                siguiente.inicio += this.longitudActiva;
                dividido.hijos.set(this.texto[siguiente.inicio], siguiente);

                if (this.ultimoNodoNuevo !== null) {
                    this.ultimoNodoNuevo.suffixLink = dividido;
                }
                this.ultimoNodoNuevo = dividido;
            }

            this.sufijosPendientes--;
            if (this.nodoActivo === this.raiz && this.longitudActiva > 0) {
                this.longitudActiva--;
                this.aristaActiva = pos - this.sufijosPendientes + 1;
            } else if (this.nodoActivo !== this.raiz) {
                this.nodoActivo = this.nodoActivo.suffixLink;
            }
        }
    }

    _asignarIndices(nodo, altura) {
        if (nodo.hijos.size === 0) {
            nodo.indiceSufijo = this.texto.length - altura;
            return;
        }
        for (const hijo of nodo.hijos.values()) {
            this._asignarIndices(hijo, altura + hijo.longitudArista());
        }
    }

    analizarPlagio() {
        let maxAltura = 0;
        let inicioLCS = 0;

        const dfs = (nodo, alturaActual) => {
            if (nodo.indiceSufijo !== -1) {
                if (nodo.indiceSufijo < this.longitudA) return 1;
                if (nodo.indiceSufijo > this.longitudA) return 2;
                return 0;
            }
            let mascara = 0;
            for (const hijo of nodo.hijos.values()) {
                mascara |= dfs(hijo, alturaActual + hijo.longitudArista());
            }
            if (mascara === 3 && alturaActual > maxAltura && nodo !== this.raiz) {
                maxAltura = alturaActual;
                inicioLCS = nodo.finObj.val - alturaActual + 1;
            }
            return mascara;
        };

        dfs(this.raiz, 0);

        const fragmento = maxAltura > 0 ? this.texto.substring(inicioLCS, inicioLCS + maxAltura) : "";
        const lenB = this.texto.length - this.longitudA - 2;
        const similitud = (this.longitudA + lenB > 0)
            ? ((2 * maxAltura) / (this.longitudA + lenB)) * 100
            : 0;

        return {
            fragmento,
            longitudLCS: maxAltura,
            similitud: similitud.toFixed(2),
            nodosTotales: this.nodosCreados
        };
    }
}

// ============================================================================
// Controlador de Interfaz Web
// ============================================================================
let trieGlobal = new Trie();
let tstGlobal = new TST();

function indexarCodigos() {
    const codA = document.getElementById("codigoA").value;
    const codB = document.getElementById("codigoB").value;
    const tokens = [...Lexer.extraerTokens(codA), ...Lexer.extraerTokens(codB)];

    trieGlobal = new Trie();
    tstGlobal = new TST();

    for (const tok of tokens) {
        trieGlobal.insertar(tok);
        tstGlobal.insertar(tok);
    }

    document.getElementById("trieTokens").textContent = tokens.length;
    document.getElementById("tstTokens").textContent = tokens.length;
    document.getElementById("trieNodos").textContent = trieGlobal.nodosCreados;
    document.getElementById("tstNodos").textContent = tstGlobal.nodosCreados;
    document.getElementById("trieMem").textContent = `${trieGlobal.obtenerMemoriaBytes().toLocaleString()} B`;
    document.getElementById("tstMem").textContent = `${tstGlobal.obtenerMemoriaBytes().toLocaleString()} B`;

    actualizarAutocompletado();
}

function actualizarAutocompletado() {
    const prefijo = document.getElementById("prefijoInput").value.trim();
    const lista = document.getElementById("listaSugerencias");
    lista.innerHTML = "";

    if (!prefijo) {
        lista.innerHTML = '<li class="empty">Escribe un prefijo arriba para buscar...</li>';
        document.getElementById("trieTiempo").textContent = "0.00 ms";
        document.getElementById("tstTiempo").textContent = "0.00 ms";
        return;
    }

    const t0 = performance.now();
    const resTrie = trieGlobal.autocompletar(prefijo);
    const t1 = performance.now();

    const t2 = performance.now();
    const resTST = tstGlobal.autocompletar(prefijo);
    const t3 = performance.now();

    document.getElementById("trieTiempo").textContent = `${(t1 - t0).toFixed(4)} ms`;
    document.getElementById("tstTiempo").textContent = `${(t3 - t2).toFixed(4)} ms`;

    if (resTST.length === 0) {
        lista.innerHTML = '<li class="empty">Sin coincidencias para ese prefijo.</li>';
        return;
    }

    resTST.sort((a, b) => b.frecuencia - a.frecuencia);
    for (const item of resTST) {
        const li = document.createElement("li");
        li.innerHTML = `<span>${item.palabra}</span><span class="freq-badge">freq: ${item.frecuencia}</span>`;
        lista.appendChild(li);
    }
}

function ejecutarAnalisisPlagio() {
    const normA = Lexer.normalizarCodigo(document.getElementById("codigoA").value);
    const normB = Lexer.normalizarCodigo(document.getElementById("codigoB").value);

    const t0 = performance.now();
    const st = new GeneralizedSuffixTree(normA, normB);
    const reporte = st.analizarPlagio();
    const t1 = performance.now();

    document.getElementById("statSimilitud").textContent = `${reporte.similitud}%`;
    document.getElementById("statLCSLen").textContent = `${reporte.longitudLCS} chars`;
    document.getElementById("statSTNodos").textContent = reporte.nodosTotales;
    document.getElementById("statSTTiempo").textContent = `${(t1 - t0).toFixed(3)} ms`;
    document.getElementById("lcsTexto").textContent = reporte.fragmento || "(Sin coincidencias comunes)";

    document.getElementById("resultadoPlagio").classList.remove("hidden");
}

document.addEventListener("DOMContentLoaded", () => {
    indexarCodigos();
    document.getElementById("prefijoInput").addEventListener("input", actualizarAutocompletado);
    document.getElementById("btnIndexar").addEventListener("click", indexarCodigos);
    document.getElementById("btnAnalizarPlagio").addEventListener("click", ejecutarAnalisisPlagio);
});