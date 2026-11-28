#include "Huffman.hpp"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <queue>
#include <sstream>
#include <stdexcept>

using namespace std;

// ---------------------------------------------------------------------------
// Auxiliares internos (visiveis apenas neste arquivo)
// ---------------------------------------------------------------------------
namespace
{

// Empacota bits em bytes, do bit mais significativo para o menos significativo
class EscritorBits
{
private:
    string bytes;
    unsigned char atual;
    int usados;   // quantos bits de 'atual' ja foram preenchidos

public:
    EscritorBits() : atual(0), usados(0) {}

    void escreverBit(bool bit)
    {
        atual = static_cast<unsigned char>((atual << 1) | (bit ? 1 : 0));
        usados++;

        if (usados == 8)
        {
            bytes.push_back(static_cast<char>(atual));
            atual = 0;
            usados = 0;
        }
    }

    void escrever(const string& codigo)
    {
        for (char c : codigo) escreverBit(c == '1');
    }

    // Completa o ultimo byte com zeros e devolve todos os bytes
    string finalizar()
    {
        if (usados > 0)
        {
            atual = static_cast<unsigned char>(atual << (8 - usados));
            bytes.push_back(static_cast<char>(atual));
            atual = 0;
            usados = 0;
        }
        return bytes;
    }
};

// Le bits de uma sequencia de bytes, na mesma ordem em que foram escritos
class LeitorBits
{
private:
    const string& dados;
    size_t pos;
    int bit;   // 0..7 dentro do byte atual

public:
    LeitorBits(const string& dados, size_t inicio) : dados(dados), pos(inicio), bit(0) {}

    bool lerBit()
    {
        if (pos >= dados.size())
        {
            throw runtime_error("Dados comprimidos truncados.");
        }

        unsigned char byte = static_cast<unsigned char>(dados[pos]);
        bool valor = ((byte >> (7 - bit)) & 1) != 0;

        bit++;
        if (bit == 8)
        {
            bit = 0;
            pos++;
        }
        return valor;
    }
};

void escreverUint16(string& saida, uint32_t v)
{
    saida.push_back(static_cast<char>(v & 0xFF));
    saida.push_back(static_cast<char>((v >> 8) & 0xFF));
}

void escreverUint32(string& saida, uint32_t v)
{
    for (int i = 0; i < 4; i++)
    {
        saida.push_back(static_cast<char>((v >> (8 * i)) & 0xFF));
    }
}

uint32_t lerUint8(const string& dados, size_t& pos)
{
    if (pos + 1 > dados.size()) throw runtime_error("Cabecalho comprimido truncado.");
    return static_cast<unsigned char>(dados[pos++]);
}

uint32_t lerUint16(const string& dados, size_t& pos)
{
    uint32_t b0 = lerUint8(dados, pos);
    uint32_t b1 = lerUint8(dados, pos);
    return b0 | (b1 << 8);
}

uint32_t lerUint32(const string& dados, size_t& pos)
{
    uint32_t v = 0;
    for (int i = 0; i < 4; i++)
    {
        v |= lerUint8(dados, pos) << (8 * i);
    }
    return v;
}

bool lerArquivoBinario(const string& nome, string& conteudo)
{
    ifstream arquivo(nome, ios::binary);
    if (!arquivo.is_open()) return false;

    stringstream buffer;
    buffer << arquivo.rdbuf();
    conteudo = buffer.str();
    return true;
}

bool escreverArquivoBinario(const string& nome, const string& conteudo)
{
    ofstream arquivo(nome, ios::binary);
    if (!arquivo.is_open()) return false;

    arquivo.write(conteudo.data(), conteudo.size());
    return static_cast<bool>(arquivo);
}

// Nome legivel do byte, para a tabela impressa
string nomeSimbolo(int s)
{
    if (s == '\n') return "\\n";
    if (s == '\r') return "\\r";
    if (s == '\t') return "\\t";
    if (s == ' ')  return "' '";
    if (s > 32 && s < 127) return string(1, static_cast<char>(s));

    stringstream ss;
    ss << "0x" << hex << uppercase << setw(2) << setfill('0') << s;
    return ss.str();
}

}  // namespace

// ---------------------------------------------------------------------------
// Huffman
// ---------------------------------------------------------------------------
Huffman::Huffman() : raiz(-1), frequencias(256, 0), codigos(256)
{
}

void Huffman::reiniciar()
{
    nos.clear();
    raiz = -1;
    frequencias.assign(256, 0);
    codigos.assign(256, "");
}

void Huffman::construirArvore()
{
    nos.clear();
    raiz = -1;

    // "a vem depois de b na fila": menor frequencia primeiro;
    // em empate, menor simbolo da subarvore primeiro (criterio deterministico)
    auto depois = [this](int a, int b)
    {
        const No& x = nos[a];
        const No& y = nos[b];
        if (x.frequencia != y.frequencia) return x.frequencia > y.frequencia;
        return x.menorSimbolo > y.menorSimbolo;
    };
    priority_queue<int, vector<int>, decltype(depois)> fila(depois);

    // Uma folha para cada simbolo que ocorre
    for (int s = 0; s < 256; s++)
    {
        if (frequencias[s] > 0)
        {
            No folha = {s, frequencias[s], s, -1, -1};
            nos.push_back(folha);
            fila.push(static_cast<int>(nos.size()) - 1);
        }
    }

    if (fila.empty()) return;   // texto vazio: sem arvore

    // Junta sempre os dois nos de menor frequencia
    while (fila.size() > 1)
    {
        int a = fila.top(); fila.pop();   // menor -> filho esquerdo (bit 0)
        int b = fila.top(); fila.pop();   // segundo menor -> filho direito (bit 1)

        No pai;
        pai.simbolo = -1;
        pai.frequencia = nos[a].frequencia + nos[b].frequencia;
        pai.menorSimbolo = min(nos[a].menorSimbolo, nos[b].menorSimbolo);
        pai.esquerdo = a;
        pai.direito = b;

        nos.push_back(pai);
        fila.push(static_cast<int>(nos.size()) - 1);
    }

    raiz = fila.top();
}

void Huffman::gerarCodigos(int indice, const string& caminho)
{
    const No& no = nos[indice];

    if (no.esquerdo == -1)   // folha
    {
        // Texto com um unico simbolo distinto: a raiz e a propria folha,
        // entao o caminho seria vazio. Usa-se o codigo "0".
        codigos[no.simbolo] = caminho.empty() ? "0" : caminho;
        return;
    }

    gerarCodigos(no.esquerdo, caminho + '0');
    gerarCodigos(no.direito, caminho + '1');
}

string Huffman::comprimir(const string& texto)
{
    if (texto.size() > 0xFFFFFFFFu)
    {
        throw length_error("Texto grande demais para este formato (limite de 4 GB).");
    }

    reiniciar();

    for (unsigned char c : texto) frequencias[c]++;

    construirArvore();
    if (raiz != -1) gerarCodigos(raiz, "");

    // Cabecalho
    string saida;
    escreverUint32(saida, static_cast<uint32_t>(texto.size()));

    uint32_t distintos = 0;
    for (int s = 0; s < 256; s++)
    {
        if (frequencias[s] > 0) distintos++;
    }
    escreverUint16(saida, distintos);

    for (int s = 0; s < 256; s++)
    {
        if (frequencias[s] > 0)
        {
            saida.push_back(static_cast<char>(s));
            escreverUint32(saida, frequencias[s]);
        }
    }

    // Bits dos codigos
    EscritorBits escritor;
    for (unsigned char c : texto) escritor.escrever(codigos[c]);
    saida += escritor.finalizar();

    return saida;
}

string Huffman::descomprimir(const string& dados)
{
    reiniciar();

    size_t pos = 0;
    uint32_t total = lerUint32(dados, pos);
    uint32_t distintos = lerUint16(dados, pos);

    if (distintos > 256) throw runtime_error("Cabecalho comprimido invalido.");

    uint64_t soma = 0;
    for (uint32_t i = 0; i < distintos; i++)
    {
        uint32_t simbolo = lerUint8(dados, pos);
        uint32_t freq = lerUint32(dados, pos);

        if (freq == 0 || frequencias[simbolo] != 0)
        {
            throw runtime_error("Cabecalho comprimido invalido.");
        }
        frequencias[simbolo] = freq;
        soma += freq;
    }

    if (soma != total) throw runtime_error("Cabecalho comprimido inconsistente.");

    string saida;
    if (total == 0) return saida;

    construirArvore();
    gerarCodigos(raiz, "");

    saida.reserve(total);
    LeitorBits leitor(dados, pos);

    for (uint32_t i = 0; i < total; i++)
    {
        int atual = raiz;

        if (nos[atual].esquerdo == -1)
        {
            leitor.lerBit();   // so ha um simbolo: consome o bit "0" do codigo
        }
        else
        {
            // Desce na arvore ate chegar a uma folha
            while (nos[atual].esquerdo != -1)
            {
                atual = leitor.lerBit() ? nos[atual].direito : nos[atual].esquerdo;
            }
        }

        saida.push_back(static_cast<char>(nos[atual].simbolo));
    }

    return saida;
}

bool Huffman::comprimirArquivo(const string& arquivoEntrada, const string& arquivoSaida)
{
    string texto;
    if (!lerArquivoBinario(arquivoEntrada, texto)) return false;

    return escreverArquivoBinario(arquivoSaida, comprimir(texto));
}

bool Huffman::descomprimirArquivo(const string& arquivoEntrada, const string& arquivoSaida)
{
    string dados;
    if (!lerArquivoBinario(arquivoEntrada, dados)) return false;

    return escreverArquivoBinario(arquivoSaida, descomprimir(dados));
}

const vector<uint32_t>& Huffman::getFrequencias() const
{
    return frequencias;
}

const vector<string>& Huffman::getCodigos() const
{
    return codigos;
}

void Huffman::imprimirTabela(ostream& os) const
{
    vector<int> simbolos;
    for (int s = 0; s < 256; s++)
    {
        if (frequencias[s] > 0) simbolos.push_back(s);
    }

    // Mais frequentes primeiro; em empate, pelo valor do simbolo
    sort(simbolos.begin(), simbolos.end(), [this](int a, int b)
    {
        if (frequencias[a] != frequencias[b]) return frequencias[a] > frequencias[b];
        return a < b;
    });

    os << setw(9) << "Simbolo" << setw(12) << "Frequencia" << "  Codigo\n";
    for (int s : simbolos)
    {
        os << setw(9) << nomeSimbolo(s)
           << setw(12) << frequencias[s]
           << "  " << codigos[s] << "\n";
    }
}
