#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <limits>
#include <cstdlib>
#include "KMP.hpp"
#include "huffman.hpp"

using namespace std;

void limparBuffer()
{
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// funcao auxiliar para congelar a tela
void pausarTela()
{
    cout << "\n[ Pressione ENTER para voltar ao menu ]";
    limparBuffer();
}

// funcao auxiliar para limpar a tela
void limparTela()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

int main()
{
    int opcao = -1;
    KMP kmp;
    Huffman huffman;

    string txt = kmp.lerArquivoTexto("txts/hino.txt");

    while (opcao != 0)
    {
        limparTela();
        cout << "|                    MENU DE TESTES                    |\n";
        cout << "1. Algoritmo de busca textual KMP, no hino nacional brasileiro\n";
        cout << "2. Algoritmo de compressão de huffman\n";

        if (!(cin >> opcao))
        {
            limparBuffer();
            continue;
        }

        limparBuffer(); // limpa o enter
        limparTela();
        if (opcao == 1)
        {
            // string padrao;
            // cout << "Digite o padrão que deseja procurar no hino nacional brasileiro: \n";
            // cin >> padrao;
            // kmp.setPadrao(padrao);
            // vector<int> ocorrencias = kmp.buscar(txt);

            string padrao;
            cout << "Digite o padrão que deseja procurar no hino nacional brasileiro: ";
            getline(cin, padrao); // lê a palavra (o buffer já foi limpo antes)

            if (padrao.empty())
            {
                cout << "Padrão vazio.\n";
            }
            else
            {
                kmp.setPadrao(padrao);
                vector<int> pos = kmp.buscar(txt);

                if (pos.empty())
                {
                    cout << "Nenhuma ocorrência de \"" << padrao << "\".\n";
                }
                else
                {
                    cout << pos.size() << " ocorrência(s) de \"" << padrao << "\":\n";
                    for (size_t k = 0; k < pos.size(); k++)
                    {
                        cout << "  " << (k + 1) << "ª: posição " << pos[k] << "\n";
                    }
                }
            }

            cout << "\nPressione Enter para voltar ao menu...";
            cin.get();
        }
        else if (opcao == 2)
        {
            // int escolha;
            // string texto;
            // cout << "Deseja escrever o texto (1) ou comprimir algum dos textos pré definidos (2)?\n";
            // if (!(cin >> escolha))
            // {
            //     limparBuffer();
            //     continue;
            // }

            // if(escolha == 1){
            //     cout << "Digite o texto que deseja comprimir.\n";
            //     cin >> texto;
            // } else if (escolha == 2){
            //     cout << "Escolha algum dos textos\n";
            //     cout << "1. hino nacional\n";

            //     int arq;
            //     cin >> arq;

            //     if(arq == 1){
            //         texto = kmp.lerArquivoTexto("txts/hino.txt");
            //     }
            // }

            // string compressao = huffman.comprimir(texto);
            // cout << compressao;
            // limparBuffer();

            // cout << "\nPressione Enter para voltar ao menu...";
            // cin.get();

            int escolha;
            string texto;
            cout << "Deseja escrever o texto (1) ou comprimir algum dos textos pré definidos (2)?\n";
            if (!(cin >> escolha))
            {
                limparBuffer();
                continue;
            }
            limparBuffer(); // descarta o Enter que sobrou

            if (escolha == 1)
            {
                cout << "Digite o texto que deseja comprimir:\n";
                getline(cin, texto);
            }
            else if (escolha == 2)
            {
                cout << "Escolha algum dos textos\n";
                cout << "1. hino nacional\n";

                int arq;
                if (!(cin >> arq))
                {
                    limparBuffer();
                    continue;
                }
                limparBuffer();

                if (arq == 1)
                {
                    texto = KMP::lerArquivoTexto("txts/hino.txt");
                }
            }

            if (texto.empty())
            {
                cout << "Nenhum texto para comprimir.\n";
            }
            else
            {
                string compressao = huffman.comprimir(texto);

                cout << fixed << setprecision(2); // precisa de #include <iomanip>
                cout << "Tamanho original:   " << texto.size() << " bytes\n";
                cout << "Tamanho comprimido: " << compressao.size() << " bytes\n";
                cout << "Taxa de compressão: "
                     << 100.0 * (1.0 - static_cast<double>(compressao.size()) / texto.size())
                     << "%\n\n";

                huffman.imprimirTabela();
            }

            cout << "\nPressione Enter para voltar ao menu...";
            cin.get();
        }
    }
}
