#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

class Huffman
{
private:
    struct No
    {
        int simbolo;
        uint32_t frequencia;
        int menorSimbolo;
        int esquerdo; // indice do filho esquerdo em nos
        int direito;  // indice do filho direito em nos
    };

    std::vector<No> nos;
    int raiz;
    std::vector<uint32_t> frequencias;
    std::vector<std::string> codigos;

    void reiniciar();
    void construirArvore();
    void gerarCodigos(int indice, const std::string& caminho);

public:
    Huffman();

    // o resultado e binario e pode conter bytes nulos
    std::string comprimir(const std::string& texto);
    std::string descomprimir(const std::string& dados);

    bool comprimirArquivo(const std::string& arquivoEntrada, const std::string& arquivoSaida);
    bool descomprimirArquivo(const std::string& arquivoEntrada, const std::string& arquivoSaida);

    const std::vector<uint32_t>& getFrequencias() const;
    const std::vector<std::string>& getCodigos() const;

    void imprimirTabela(std::ostream& os = std::cout) const;
};

#endif
