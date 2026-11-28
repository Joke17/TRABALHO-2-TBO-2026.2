#ifndef CORRETOR_HPP
#define CORRETOR_HPP

#include <cstdint>
#include <string>
#include <vector>

class CorretorOrtografico
{
public:
    struct ErroOrtografico
    {
        std::string palavraOriginal;
        std::string palavraNormalizada;
        int linha;
        int posicaoByte;
    };

    struct Sugestao
    {
        std::string palavra;
        int distancia;
    };

private:
    struct Aresta
    {
        unsigned char byte;
        int destino;
    };

    struct NoTrie
    {
        std::vector<Aresta> filhos;
        bool fimPalavra;

        NoTrie() : fimPalavra(false) {}
    };

    std::vector<NoTrie> nos;
    std::vector<std::string> palavras;
    std::vector<std::vector<uint32_t>> palavrasCP; // evita decodificar durante a distancia

    void inserirNaTrie(const std::string& palavraNorm);

    static std::string paraMinusculasUTF8(const std::string& s);
    static std::vector<uint32_t> paraCodepointsUTF8(const std::string& s);
    static bool ehLetraCP(uint32_t cp);

    static void mergeSortSugestoes(std::vector<Sugestao>& lista, int esq, int dir);
    static void intercalarSugestoes(std::vector<Sugestao>& lista, int esq, int meio, int dir);

public:
    CorretorOrtografico();

    void limpar();

    void adicionarPalavra(const std::string& palavra);

    bool carregarDicionarioArquivo(const std::string& nomeArquivo);

    void carregarDicionarioBasico();

    size_t tamanhoDicionario() const;

    bool existeNoDicionario(const std::string& palavra) const;

    std::vector<ErroOrtografico> encontrarErros(const std::string& texto) const;

    static int distanciaLevenshtein(const std::vector<uint32_t>& a,
                                    const std::vector<uint32_t>& b);

    std::vector<Sugestao> sugerirCorrecoes(const std::string& palavraErrada,
                                           int maxSugestoes = 5,
                                           int distanciaMaxima = 2) const;

        // modulo 5 -  devolve o texto original com os erros destacados entre colchetes
    static std::string marcarErrosNoTexto(const std::string& texto,
                                          const std::vector<ErroOrtografico>& erros);
};

#endif