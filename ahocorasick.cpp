#include "ahocorasick.hpp"
#include "kmp.hpp"

#include <chrono>
#include <queue>

using namespace std;

AhoCorasick::No::No() : falha(0), saidaFalha(-1)
{
    for (int i = 0; i < 256; i++) filhos[i] = -1;
}

AhoCorasick::AhoCorasick(bool ignorarMaiusculas)
    : ignorarMaiusculas(ignorarMaiusculas), construido(false)
{
    limpar();
}

string AhoCorasick::paraMinusculasUTF8(const string& s)
{
    string res = s;

    for (size_t i = 0; i < res.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(res[i]);

        if (c >= 'A' && c <= 'Z')
        {
            res[i] = static_cast<char>(c + 32);
        }
        else if (c == 0xC3 && i + 1 < res.size())
        {
            unsigned char prox = static_cast<unsigned char>(res[i + 1]);
            if (prox >= 0x80 && prox <= 0x9E && prox != 0x97)
            {
                res[i + 1] = static_cast<char>(prox + 0x20);
            }
            i++;
        }
    }

    return res;
}

void AhoCorasick::limpar()
{
    nos.clear();
    nos.push_back(No());
    padroesOriginais.clear();
    padroesBusca.clear();
    construido = false;
}

void AhoCorasick::setIgnorarMaiusculas(bool ignorar)
{
    if (ignorarMaiusculas == ignorar) return;
    ignorarMaiusculas = ignorar;

    vector<string> copia = padroesOriginais;
    setPadroes(copia);
}

bool AhoCorasick::getIgnorarMaiusculas() const
{
    return ignorarMaiusculas;
}

void AhoCorasick::adicionarPadrao(const string& padrao)
{
    if (padrao.empty()) return;

    int id = static_cast<int>(padroesOriginais.size());
    string norm = ignorarMaiusculas ? paraMinusculasUTF8(padrao) : padrao;

    padroesOriginais.push_back(padrao);
    padroesBusca.push_back(norm);

    int atual = 0;
    for (unsigned char c : norm)
    {
        if (nos[atual].filhos[c] == -1)
        {
            nos[atual].filhos[c] = static_cast<int>(nos.size());
            nos.push_back(No());
        }
        atual = nos[atual].filhos[c];
    }

    nos[atual].padroes.push_back(id);
    construido = false;
}

void AhoCorasick::setPadroes(const vector<string>& padroes)
{
    limpar();
    for (const string& p : padroes)
    {
        adicionarPadrao(p);
    }
    construir();
}

void AhoCorasick::construir()
{
    queue<int> fila;

    // filhos da raiz voltam para ela quando nao ha prefixo em comum
    for (int c = 0; c < 256; c++)
    {
        int filho = nos[0].filhos[c];
        if (filho != -1)
        {
            nos[filho].falha = 0;
            nos[filho].saidaFalha = -1;
            fila.push(filho);
        }
        else
        {
            nos[0].filhos[c] = 0;
        }
    }

    while (!fila.empty())
    {
        int u = fila.front();
        fila.pop();

        for (int c = 0; c < 256; c++)
        {
            int v = nos[u].filhos[c];
            if (v != -1)
            {
                int f = nos[nos[u].falha].filhos[c];
                nos[v].falha = f;
                nos[v].saidaFalha = !nos[f].padroes.empty() ? f : nos[f].saidaFalha;
                fila.push(v);
            }
            else
            {
                nos[u].filhos[c] = nos[nos[u].falha].filhos[c];
            }
        }
    }

    construido = true;
}

vector<AhoCorasick::Ocorrencia> AhoCorasick::buscar(const string& texto)
{
    vector<Ocorrencia> resultado;
    if (padroesOriginais.empty() || texto.empty()) return resultado;

    if (!construido) construir();

    string textoNorm;
    const string& textoBusca = ignorarMaiusculas
        ? (textoNorm = paraMinusculasUTF8(texto))
        : texto;

    int estado = 0;

    for (int i = 0; i < static_cast<int>(textoBusca.size()); i++)
    {
        unsigned char c = static_cast<unsigned char>(textoBusca[i]);
        estado = nos[estado].filhos[c];

        int temp = !nos[estado].padroes.empty() ? estado : nos[estado].saidaFalha;
        while (temp != -1)
        {
            for (int id : nos[temp].padroes)
            {
                int posInicial = i - static_cast<int>(padroesBusca[id].size()) + 1;
                resultado.push_back({id, padroesOriginais[id], posInicial});
            }
            temp = nos[temp].saidaFalha;
        }
    }

    return resultado;
}

vector<int> AhoCorasick::buscaIngenua(const string& texto,
                                      const string& padrao,
                                      bool ignorarMaiusculas)
{
    vector<int> ocorrencias;
    int n = static_cast<int>(texto.size());
    int m = static_cast<int>(padrao.size());

    if (m == 0 || m > n) return ocorrencias;

    string textoNorm, padraoNorm;
    const string& t = ignorarMaiusculas ? (textoNorm = paraMinusculasUTF8(texto)) : texto;
    const string& p = ignorarMaiusculas ? (padraoNorm = paraMinusculasUTF8(padrao)) : padrao;

    for (int i = 0; i <= n - m; i++)
    {
        int j = 0;
        while (j < m && t[i + j] == p[j])
        {
            j++;
        }
        if (j == m)
        {
            ocorrencias.push_back(i);
        }
    }

    return ocorrencias;
}

AhoCorasick::ResultadoBenchmark AhoCorasick::compararDesempenho(
    const string& texto,
    const vector<string>& padroes,
    bool ignorarMaiusculas)
{
    ResultadoBenchmark res = {0, 0, 0, 0, 0, 0};

    string textoBase = ignorarMaiusculas ? paraMinusculasUTF8(texto) : texto;
    vector<string> padroesBase;
    padroesBase.reserve(padroes.size());
    for (const string& p : padroes)
    {
        if (!p.empty())
        {
            padroesBase.push_back(ignorarMaiusculas ? paraMinusculasUTF8(p) : p);
        }
    }

    auto t0 = chrono::high_resolution_clock::now();
    for (const string& p : padroesBase)
    {
        res.totalIngenua += buscaIngenua(textoBase, p, false).size();
    }
    auto t1 = chrono::high_resolution_clock::now();

    KMP kmp(false);
    auto t2 = chrono::high_resolution_clock::now();
    for (const string& p : padroesBase)
    {
        kmp.setPadrao(p);
        res.totalKmp += kmp.buscar(textoBase).size();
    }
    auto t3 = chrono::high_resolution_clock::now();

    AhoCorasick aho(false);
    auto t4 = chrono::high_resolution_clock::now();
    aho.setPadroes(padroesBase);
    res.totalAho = aho.buscar(textoBase).size();
    auto t5 = chrono::high_resolution_clock::now();

    res.tempoIngenuaUs = chrono::duration_cast<chrono::microseconds>(t1 - t0).count();
    res.tempoKmpUs     = chrono::duration_cast<chrono::microseconds>(t3 - t2).count();
    res.tempoAhoUs     = chrono::duration_cast<chrono::microseconds>(t5 - t4).count();

    return res;
}