#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// Constroi a tabela LPS (maior prefixo proprio que tambem e sufixo)
// Custo: O(m), onde m = tamanho do padrao
vector<int> construirLPS(const string& padrao)
{
    int m = padrao.size();
    vector<int> lps(m, 0);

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

    return lps;
}

// Busca todas as ocorrencias do padrao no texto (inclusive sobrepostas)
// Retorna as posicoes iniciais (indice 0) de cada ocorrencia
// Custo: O(n + m)
vector<int> buscarKMP(const string& texto, const string& padrao)
{
    vector<int> ocorrencias;
    int n = texto.size();
    int m = padrao.size();

    if (m == 0 || m > n) return ocorrencias;

    vector<int> lps = construirLPS(padrao);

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

string lerArquivoTexto(const string& nomeArquivo)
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

int main()
{
    string texto = lerArquivoTexto("hino.txt");
    string padrao = "ABABC";

    cin >> padrao;

    // vector<int> lps = construirLPS(padrao);
    // cout << "Tabela LPS de \"" << padrao << "\": ";
    // for (int v : lps) cout << v << " ";
    // cout << endl;

    vector<int> pos = buscarKMP(texto, padrao);

    if (pos.empty())
    {
        cout << "Padrao nao encontrado." << endl;
    }
    else
    {
        cout << "Padrao encontrado nas posicoes: ";
        for (int p : pos) cout << p << " ";
        cout << endl;
    }

    return 0;
}