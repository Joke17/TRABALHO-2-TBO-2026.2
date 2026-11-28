#ifndef AHOCORASICK_HPP
#define AHOCORASICK_HPP

#include <string>
#include <vector>

class AhoCorasick
{
public:
    struct Ocorrencia
    {
        int idPadrao;
        std::string padrao;
        int posicao;
    };

    struct ResultadoBenchmark
    {
        long long tempoIngenuaUs;
        long long tempoKmpUs;
        long long tempoAhoUs;
        size_t totalIngenua;
        size_t totalKmp;
        size_t totalAho;
    };

private:
    struct No
    {
        int filhos[256];
        int falha;
        int saidaFalha; // padrao encontrado em um estado menor da trie
        std::vector<int> padroes;

        No();
    };

    std::vector<No> nos;
    std::vector<std::string> padroesOriginais;
    std::vector<std::string> padroesBusca;
    bool ignorarMaiusculas;
    bool construido;

    static std::string paraMinusculasUTF8(const std::string& s);

public:
    explicit AhoCorasick(bool ignorarMaiusculas = true);

    void limpar();
    void setIgnorarMaiusculas(bool ignorar);
    bool getIgnorarMaiusculas() const;

    void adicionarPadrao(const std::string& padrao);

    void setPadroes(const std::vector<std::string>& padroes);

    void construir();

    std::vector<Ocorrencia> buscar(const std::string& texto);

    static std::vector<int> buscaIngenua(const std::string& texto, const std::string& padrao, 
        bool ignorarMaiusculas = true);

    static ResultadoBenchmark compararDesempenho(const std::string& texto, const std::vector<std::string>& padroes, 
        bool ignorarMaiusculas = true);
};

#endif