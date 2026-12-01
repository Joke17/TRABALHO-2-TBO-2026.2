#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <limits>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h> // para impressao correta de acentos no windows
#endif
#include "kmp.hpp"
#include "wildcard.hpp"
#include "ahocorasick.hpp"
#include "corretor.hpp"
#include "huffman.hpp"

//pra rodar os codigos
//g++ -O2 main.cpp kmp.cpp huffman.cpp wildcard.cpp ahocorasick.cpp corretor.cpp -o programa.exe  
//.\programa.exe

//essa flag -O2 meio que ativa o nivel de otimização moderada na hora de compilar 

using namespace std;

void limparBuffer()
{
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void pausarTela()
{
    cout << "\n[ Pressione ENTER para voltar ao menu ]";
    cin.get();
}

void limparTela()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

vector<string> separarPorVirgula(const string& linha)
{
    vector<string> itens;
    stringstream ss(linha);
    string pedaco;

    while (getline(ss, pedaco, ','))
    {
        size_t ini = 0;
        while (ini < pedaco.size() && pedaco[ini] == ' ') ini++;
        size_t fim = pedaco.size();
        while (fim > ini && pedaco[fim - 1] == ' ') fim--;

        if (fim > ini)
        {
            itens.push_back(pedaco.substr(ini, fim - ini));
        }
    }

    return itens;
}

void testarKMP(KMP& kmp, const string& txt)
{
    cout << "=== Busca textual com KMP ===\n\n";

    if (txt.empty())
    {
        cout << "Erro: o texto base (txts/hino.txt) nao foi carregado.\n";
        return;
    }

    char resp;
    cout << "Diferenciar maiusculas de minusculas? (s/n): ";
    cin >> resp;
    limparBuffer();

    kmp.setIgnorarMaiusculas(resp != 's' && resp != 'S');

    string padrao;
    cout << "Digite o padrao que deseja procurar no Hino Nacional: ";
    getline(cin, padrao);

    if (padrao.empty())
    {
        cout << "\nPadrao vazio.\n";
        return;
    }

    auto inicio = chrono::high_resolution_clock::now();
    kmp.setPadrao(padrao);
    vector<int> pos = kmp.buscar(txt);
    auto fim = chrono::high_resolution_clock::now();

    auto duracaoUs = chrono::duration_cast<chrono::microseconds>(fim - inicio).count();

    cout << "\n";
    if (pos.empty())
    {
        cout << "Nenhuma ocorrencia de \"" << padrao << "\".\n";
    }
    else
    {
        cout << pos.size() << " ocorrencia(s) de \"" << padrao << "\":\n";
        for (size_t k = 0; k < pos.size(); k++)
        {
            cout << "  " << (k + 1) << "a: posicao " << pos[k] << "\n";
        }
    }

    cout << "\nTempo de execucao: " << duracaoUs << " us\n";
}

void testarWildcard(const string& txt)
{
    cout << "=== Busca com wildcard ('*') ===\n\n";

    if (txt.empty())
    {
        cout << "Erro: o texto base (txts/hino.txt) nao foi carregado.\n";
        return;
    }

    char resp;
    cout << "Diferenciar maiusculas de minusculas? (s/n): ";
    cin >> resp;
    limparBuffer();

    bool ignorar = (resp != 's' && resp != 'S');

    string padrao;
    cout << "Digite o padrao usando '*' como coringa (ex: p*tria, br*s*l): ";
    getline(cin, padrao);

    if (padrao.empty())
    {
        cout << "\nPadrao vazio.\n";
        return;
    }

    Wildcard wc(padrao, ignorar);

    auto inicio = chrono::high_resolution_clock::now();
    vector<Wildcard::Ocorrencia> ocorrencias = wc.buscar(txt);
    auto fim = chrono::high_resolution_clock::now();

    auto duracaoUs = chrono::duration_cast<chrono::microseconds>(fim - inicio).count();

    cout << "\n";
    if (ocorrencias.empty())
    {
        cout << "Nenhuma ocorrencia para \"" << padrao << "\".\n";
    }
    else
    {
        cout << ocorrencias.size() << " ocorrencia(s) para \"" << padrao << "\":\n";
        for (size_t k = 0; k < ocorrencias.size(); k++)
        {
            cout << "  " << (k + 1) << "a: pos byte " << ocorrencias[k].posicaoByte
                 << " (char " << ocorrencias[k].posicaoCaractere << ")"
                 << " -> \"" << ocorrencias[k].trecho << "\"\n";
        }
    }

    cout << "\nTempo de execucao: " << duracaoUs << " us\n";
}

void testarAhoCorasick(const string& hino)
{
    cout << "=== Aho-Corasick ===\n\n";

    if (hino.empty())
    {
        cout << "Erro: o texto base (txts/hino.txt) nao foi carregado.\n";
        return;
    }

    cout << "1. Buscar multiplas palavras no Hino Nacional\n";
    cout << "2. Benchmark comparativo (Ingenua vs KMP vs Aho-Corasick)\n";
    cout << "Escolha: ";

    int modo;
    if (!(cin >> modo))
    {
        limparBuffer();
        cout << "\nOpcao invalida.\n";
        return;
    }
    limparBuffer();

    if (modo == 1)
    {
        string linha;
        cout << "\nDigite as palavras separadas por virgula\n";
        cout << "(ex: brasil, patria, liberdade, amor, terra): ";
        getline(cin, linha);

        vector<string> padroes = separarPorVirgula(linha);
        if (padroes.empty())
        {
            cout << "\nNenhuma palavra informada.\n";
            return;
        }

        AhoCorasick aho(true);
        auto t0 = chrono::high_resolution_clock::now();
        aho.setPadroes(padroes);
        vector<AhoCorasick::Ocorrencia> ocorrencias = aho.buscar(hino);
        auto t1 = chrono::high_resolution_clock::now();

        auto duracaoUs = chrono::duration_cast<chrono::microseconds>(t1 - t0).count();

        cout << "\n" << ocorrencias.size() << " ocorrencia(s) encontrada(s) em " << duracaoUs << " us:\n";
        for (size_t i = 0; i < ocorrencias.size(); i++)
        {
            cout << "  " << (i + 1) << "a: \"" << ocorrencias[i].padrao
                 << "\" na posicao " << ocorrencias[i].posicao << "\n";
        }
    }
    else if (modo == 2)
    {
        // repetimos o hino para ter mais texto no benchmark
        int repeticoes = 200;
        cout << "\nQuantas vezes repetir o Hino para o teste de carga? (padrao 200): ";
        string entradaRep;
        getline(cin, entradaRep);
        if (!entradaRep.empty())
        {
            int valor = atoi(entradaRep.c_str());
            if (valor > 0) repeticoes = valor;
        }

        string textoGrande;
        textoGrande.reserve(hino.size() * repeticoes);
        for (int i = 0; i < repeticoes; i++) textoGrande += hino;

        vector<string> padroes = {
            "brasil", "pátria", "liberdade", "amor", "terra",
            "ipiranga", "salve", "forte", "céu", "morte",
            "futuro", "gigante", "natureza", "vida", "flores",
            "esperança", "cruzeiro", "glória", "justiça", "mãe"
        };

        cout << "\nDados do teste:\n";
        cout << "  Texto: " << textoGrande.size() << " bytes\n";
        cout << "  Padroes: " << padroes.size() << "\n\n";

        auto res = AhoCorasick::compararDesempenho(textoGrande, padroes, true);

        cout << left << setw(18) << "Algoritmo"
             << right << setw(14) << "Tempo (us)"
             << setw(16) << "Ocorrencias" << "\n";
        cout << "------------------------------------------------\n";
        cout << left << setw(18) << "Busca Ingenua"
             << right << setw(14) << res.tempoIngenuaUs
             << setw(16) << res.totalIngenua << "\n";
        cout << left << setw(18) << "KMP (por padrao)"
             << right << setw(14) << res.tempoKmpUs
             << setw(16) << res.totalKmp << "\n";
        cout << left << setw(18) << "Aho-Corasick"
             << right << setw(14) << res.tempoAhoUs
             << setw(16) << res.totalAho << "\n";
    }
    else
    {
        cout << "\nOpcao invalida.\n";
    }
}

void testarCorretor(CorretorOrtografico& corretor, const string& hino)
{
    cout << "=== Verificador ortografico ===\n\n";
    cout << "Dicionario carregado: " << corretor.tamanhoDicionario() << " palavras\n\n";
    cout << "1. Digitar uma frase/texto para verificar\n";
    cout << "2. Verificar o Hino Nacional\n";
    cout << "Escolha: ";

    int escolha;
    if (!(cin >> escolha))
    {
        limparBuffer();
        cout << "\nOpcao invalida.\n";
        return;
    }
    limparBuffer();

    string texto;
    if (escolha == 1)
    {
        cout << "\nDigite o texto (ex: O Brasl e uma ptra amada com liberdad):\n> ";
        getline(cin, texto);
    }
    else if (escolha == 2)
    {
        texto = hino;
    }
    else
    {
        cout << "\nOpcao invalida.\n";
        return;
    }

    if (texto.empty())
    {
        cout << "\nTexto vazio.\n";
        return;
    }

    auto t0 = chrono::high_resolution_clock::now();
    vector<CorretorOrtografico::ErroOrtografico> erros = corretor.encontrarErros(texto);
    auto t1 = chrono::high_resolution_clock::now();
    auto tempoErrosUs = chrono::duration_cast<chrono::microseconds>(t1 - t0).count();

    cout << "\nVerificacao concluida em " << tempoErrosUs << " us.\n";

    if (erros.empty())
    {
        cout << "Nenhum erro ortografico encontrado!\n";
        return;
    }

    cout << erros.size() << " possivel(is) erro(s) encontrado(s):\n\n";

    cout << "\n--- Texto com erros marcados ---\n";
    cout << CorretorOrtografico::marcarErrosNoTexto(texto, erros) << "\n";
    cout << "--------------------------------\n\n";

    for (size_t i = 0; i < erros.size(); i++)
    {
        cout << (i + 1) << ". \"" << erros[i].palavraOriginal << "\""
             << " (linha " << erros[i].linha << ", byte " << erros[i].posicaoByte << ")\n";

        vector<CorretorOrtografico::Sugestao> sugs =
            corretor.sugerirCorrecoes(erros[i].palavraNormalizada, 5, 2);

        if (sugs.empty())
        {
            cout << "   Sugestoes: nenhuma palavra proxima (distancia <= 2)\n";
        }
        else
        {
            cout << "   Sugestoes: ";
            for (size_t j = 0; j < sugs.size(); j++)
            {
                if (j > 0) cout << ", ";
                cout << sugs[j].palavra << " (dist=" << sugs[j].distancia << ")";
            }
            cout << "\n";
        }
    }
}

void testarHuffman(Huffman& huffman, const string& hino, const string& dic)
{
    cout << "=== Huffman ===\n\n";
    cout << "1. Digitar um texto manualmente\n";
    cout << "2. Usar texto pre-definido (Hino Nacional)\n";
    cout << "3. Usar texto pre-definido (dicionario)\n";
    cout << "Escolha: ";

    int escolha;
    if (!(cin >> escolha))
    {
        limparBuffer();
        cout << "\nOpcao invalida.\n";
        return;
    }
    limparBuffer();

    string texto;
    if (escolha == 1)
    {
        cout << "\nDigite o texto que deseja comprimir:\n> ";
        getline(cin, texto);
    }
    else if (escolha == 2)
    {
        texto = hino;
    }
    else if (escolha == 3)
    {
        texto = dic;
    }
    else
    {
        cout << "\nOpcao invalida.\n";
        return;
    }

    if (texto.empty())
    {
        cout << "\nNenhum texto para comprimir.\n";
        return;
    }

    auto t0 = chrono::high_resolution_clock::now();
    string comprimido = huffman.comprimir(texto);
    auto t1 = chrono::high_resolution_clock::now();
    string descomprimido = huffman.descomprimir(comprimido);
    auto t2 = chrono::high_resolution_clock::now();

    auto tempoComp = chrono::duration_cast<chrono::microseconds>(t1 - t0).count();
    auto tempoDesc = chrono::duration_cast<chrono::microseconds>(t2 - t1).count();

    double taxa = 100.0 * (1.0 - static_cast<double>(comprimido.size()) / texto.size());

    cout << fixed << setprecision(2);
    cout << "\nTamanho original:    " << texto.size() << " bytes\n";
    cout << "Tamanho comprimido:  " << comprimido.size() << " bytes\n";
    cout << "Taxa de compressao:  " << taxa << "%\n";
    cout << "Tempo compressao:    " << tempoComp << " us\n";
    cout << "Tempo descompressao: " << tempoDesc << " us\n";
    cout << "Integridade:         "
         << (descomprimido == texto ? "OK (texto identico ao original)" : "ERRO (texto divergente)")
         << "\n";

    char verTabela;
    cout << "\nDeseja exibir a tabela de simbolos/codigos? (s/n): ";
    cin >> verTabela;
    limparBuffer();

    if (verTabela == 's' || verTabela == 'S')
    {
        cout << "\n";
        huffman.imprimirTabela();
    }
}

int main()
{
    #ifdef _WIN32  //para impressao correta de acentos no windows
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    #endif

    KMP kmp;
    Huffman huffman;
    CorretorOrtografico corretor;

    string hino = KMP::lerArquivoTexto("txts/hino.txt");
    string dic = KMP::lerArquivoTexto("txts/br-utf8.txt");

    // se o arquivo nao abrir, usamos a lista menor que ja esta no codigo
    if (!corretor.carregarDicionarioArquivo("txts/br-utf8.txt"))
    {
        corretor.carregarDicionarioBasico();
    }

    int opcao = -1;

    while (opcao != 0)
    {
        limparTela();
        cout << "------------------------------------------------------\n";
        cout << "|              TRABALHO 2 - ALGORITMOS                |\n";
        cout << "------------------------------------------------------\n";
        cout << "| 1 - Busca textual (KMP)                             |\n";
        cout << "| 2 - Busca com wildcard                              |\n";
        cout << "| 3 - Aho-Corasick e comparacao                       |\n";
        cout << "| 4 - Corretor ortografico                            |\n";
        cout << "| 5 - Compressao com Huffman                          |\n";
        cout << "| 0 - Sair                                            |\n";
        cout << "------------------------------------------------------\n";
        cout << "Opcao: ";

        if (!(cin >> opcao))
        {
            limparBuffer();
            continue;
        }
        limparBuffer();

        if (opcao == 0)
        {
            cout << "\nEncerrando o programa...\n";
            break;
        }

        limparTela();

        switch (opcao)
        {
            case 1:
                testarKMP(kmp, hino);
                pausarTela();
                break;

            case 2:
                testarWildcard(hino);
                pausarTela();
                break;

            case 3:
                testarAhoCorasick(hino);
                pausarTela();
                break;

            case 4:
                testarCorretor(corretor, hino);
                pausarTela();
                break;

            case 5:
                testarHuffman(huffman, hino, dic);
                pausarTela();
                break;

            default:
                cout << "Opcao invalida. Tente novamente.\n";
                pausarTela();
                break;
        }
    }

    return 0;
}