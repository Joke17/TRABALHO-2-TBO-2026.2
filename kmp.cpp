#include "kmp.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

KMP::KMP(bool ignorarMaiusculas)
    : ignorarMaiusculas(ignorarMaiusculas)
{
}

KMP::KMP(const string& padrao, bool ignorarMaiusculas)
    : ignorarMaiusculas(ignorarMaiusculas)
{
    setPadrao(padrao);
}

string KMP::paraMinusculasUTF8(const string& s)
{
    string res = s;

    for (size_t i = 0; i < res.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(res[i]);

        if (c >= 'A' && c <= 'Z')
        {
            res[i] = static_cast<char>(c + 32);
        }
        // letras acentuadas em utf-8 comecam com 0xc3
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

void KMP::setPadrao(const string& novoPadrao)
{
    padrao = novoPadrao;
    padraoBusca = ignorarMaiusculas ? paraMinusculasUTF8(padrao) : padrao;
    construirLPS();
}

void KMP::setIgnorarMaiusculas(bool ignorar)
{
    if (ignorarMaiusculas == ignorar) return;
    ignorarMaiusculas = ignorar;
    padraoBusca = ignorarMaiusculas ? paraMinusculasUTF8(padrao) : padrao;
    construirLPS();
}

const string& KMP::getPadrao() const
{
    return padrao;
}

const vector<int>& KMP::getLPS() const
{
    return lps;
}

bool KMP::getIgnorarMaiusculas() const
{
    return ignorarMaiusculas;
}

void KMP::construirLPS()
{
    // lps faz a busca voltar so o necessario quando diverge
    int m = padraoBusca.size();
    lps.assign(m, 0);

    int tam = 0;
    int i = 1;

    while (i < m)
    {
        if (padraoBusca[i] == padraoBusca[tam])
        {
            tam++;
            lps[i] = tam;
            i++;
        }
        else if (tam != 0)
        {
            tam = lps[tam - 1];
        }
        else
        {
            lps[i] = 0;
            i++;
        }
    }
}

vector<int> KMP::buscar(const string& texto) const
{
    vector<int> ocorrencias;
    int n = texto.size();
    int m = padraoBusca.size();

    if (m == 0 || m > n) return ocorrencias;

    string textoNorm;
    const string& textoBusca = ignorarMaiusculas
        ? (textoNorm = paraMinusculasUTF8(texto))
        : texto;

    int i = 0;
    int j = 0;

    while (i < n)
    {
        if (textoBusca[i] == padraoBusca[j])
        {
            i++;
            j++;

            if (j == m)
            {
                ocorrencias.push_back(i - j);
                j = lps[j - 1];
            }
        }
        else if (j != 0)
        {
            j = lps[j - 1];
        }
        else
        {
            i++;
        }
    }

    return ocorrencias;
}

string KMP::lerArquivoTexto(const string& nomeArquivo)
{
    ifstream arquivo(nomeArquivo);

    if (!arquivo.is_open())
    {
        cout << "Erro ao abrir o arquivo: " << nomeArquivo << endl;
        return "";
    }

    stringstream buffer;
    buffer << arquivo.rdbuf();

    string texto = buffer.str();

    string limpo;
    limpo.reserve(texto.size());
    for (char c : texto)
    {
        if (c != '\r') limpo.push_back(c);
    }

    return limpo;
}