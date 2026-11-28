#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

// Compressao e descompressao de textos com o codigo de Huffman.
//
// Trabalha em nivel de BYTE (0 a 255), entao serve para qualquer texto,
// inclusive UTF-8. Um caractere acentuado ocupa 2 bytes e cada byte
// ganha seu proprio codigo.
//
// Formato dos dados comprimidos (tudo em little-endian):
//   [4 bytes] quantidade total de simbolos do texto original
//   [2 bytes] quantidade k de simbolos distintos
//   [k vezes] 1 byte do simbolo + 4 bytes da frequencia
//   [resto  ] os bits dos codigos, empacotados em bytes (bit mais
//             significativo primeiro); os bits que sobram no ultimo byte
//             sao ignorados, pois a quantidade total de simbolos e conhecida.
//
// A arvore NAO e gravada: o descompressor a reconstroi a partir das
// frequencias. Por isso o desempate entre frequencias iguais e
// deterministico (menor frequencia; em empate, menor simbolo da subarvore).
class Huffman
{
private:
    // Os nos ficam em um vector e se referenciam por indice (sem ponteiros).
    struct No
    {
        int simbolo;          // 0..255 nas folhas, -1 nos nos internos
        uint32_t frequencia;
        int menorSimbolo;     // menor simbolo da subarvore (desempate)
        int esquerdo;         // indice do filho esquerdo, -1 se for folha
        int direito;          // indice do filho direito, -1 se for folha
    };

    std::vector<No> nos;
    int raiz;                              // indice da raiz em 'nos', -1 se vazio
    std::vector<uint32_t> frequencias;     // 256 posicoes
    std::vector<std::string> codigos;      // 256 posicoes, texto de '0' e '1'

    void reiniciar();
    void construirArvore();
    void gerarCodigos(int indice, const std::string& caminho);

public:
    Huffman();

    // Comprime o texto e devolve os dados binarios (cabecalho + bits).
    // O resultado e uma std::string usada como vetor de bytes: pode conter '\0'.
    std::string comprimir(const std::string& texto);

    // Descomprime dados gerados por comprimir(). Lanca std::runtime_error
    // se os dados estiverem truncados ou invalidos.
    std::string descomprimir(const std::string& dados);

    // Versoes que trabalham direto com arquivos (leitura/escrita binaria).
    // Devolvem false se nao conseguirem abrir/gravar algum arquivo.
    // descomprimirArquivo tambem pode lancar std::runtime_error (dados invalidos).
    bool comprimirArquivo(const std::string& arquivoEntrada, const std::string& arquivoSaida);
    bool descomprimirArquivo(const std::string& arquivoEntrada, const std::string& arquivoSaida);

    // Dados da ultima compressao/descompressao (uteis para exibir e para o relatorio).
    // Ambos tem 256 posicoes, indexadas pelo valor do byte (0 a 255).
    const std::vector<uint32_t>& getFrequencias() const;
    const std::vector<std::string>& getCodigos() const;   // "" se o simbolo nao ocorre

    // Mostra a tabela simbolo / frequencia / codigo, em ordem decrescente de frequencia.
    void imprimirTabela(std::ostream& os = std::cout) const;
};

#endif
