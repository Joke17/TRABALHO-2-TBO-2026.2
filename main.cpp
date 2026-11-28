#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <limits>
#include <cstdlib>
#include "KMP.hpp"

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

    string txt = kmp.lerArquivoTexto("hino.txt");

    while (opcao != 0)
    {
        limparTela();
        cout << "|                    MENU DE TESTES                    |\n";
        cout << "1. Algoritmo de busca textual KMP, no hino nacional brasileiro\n";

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
    }
}
