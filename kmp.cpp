#include "KMP.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

KMP::KMP()
{
}

KMP::KMP(const string& padrao)
{
    setPadrao(padrao);
}

void KMP::setPadrao(const string& novoPadrao)
{
    padrao = novoPadrao;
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

void KMP::construirLPS()
{
    int m = padrao.size();
    lps.assign(m, 0);

    int tam = 0;   // tamanho do prefixo-sufixo atual
    int i = 1;     // posicao do padrao que esta sendo calculada

    while (i < m)
    {
        if (padrao[i] == padrao[tam])
        {
            tam++;
            lps[i] = tam;
            i++;
        }
        else if (tam != 0)
        {
            tam = lps[tam - 1];   // recua no padrao, sem avancar i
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
    int m = padrao.size();

    if (m == 0 || m > n) return ocorrencias;

    int i = 0;   // indice no texto (nunca retrocede)
    int j = 0;   // indice no padrao

    while (i < n)
    {
        if (texto[i] == padrao[j])
        {
            i++;
            j++;

            if (j == m)
            {
                ocorrencias.push_back(i - j);   // achou uma ocorrencia
                j = lps[j - 1];                 // continua procurando outras
            }
        }
        else if (j != 0)
        {
            j = lps[j - 1];   // desliza o padrao; i nao volta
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
    buffer << arquivo.rdbuf();   // copia o arquivo inteiro de uma vez

    string texto = buffer.str();

    string limpo;
    limpo.reserve(texto.size());
    for (char c : texto)
    {
        if (c != '\r') limpo.push_back(c);
    }

    return limpo;
}
