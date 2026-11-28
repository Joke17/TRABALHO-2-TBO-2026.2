#ifndef KMP_HPP
#define KMP_HPP

#include <string>
#include <vector>

// Busca de padrao em texto com o algoritmo de Knuth-Morris-Pratt.
// O padrao e fixado na construcao (ou com setPadrao), e a tabela LPS
// e calculada uma unica vez, podendo ser reutilizada em varios textos.
class KMP
{
private:
    std::string padrao;
    std::vector<int> lps;   // maior prefixo proprio que tambem e sufixo

    // Constroi a tabela LPS do padrao atual. Custo: O(m)
    void construirLPS();

public:
    KMP();
    explicit KMP(const std::string& padrao);

    // Troca o padrao e recalcula a tabela LPS
    void setPadrao(const std::string& novoPadrao);

    const std::string& getPadrao() const;
    const std::vector<int>& getLPS() const;

    // Devolve, em ordem crescente, a posicao inicial (indice 0) de cada
    // ocorrencia do padrao no texto, inclusive as sobrepostas. Custo: O(n)
    std::vector<int> buscar(const std::string& texto) const;

    // Le um arquivo de texto inteiro em uma string (remove o '\r').
    // Devolve string vazia se nao conseguir abrir o arquivo.
    static std::string lerArquivoTexto(const std::string& nomeArquivo);
};

#endif
