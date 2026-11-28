#ifndef WILDCARD_HPP
#define WILDCARD_HPP

#include <cstdint>
#include <string>
#include <vector>

class Wildcard
{
public:
    struct Ocorrencia
    {
        int posicaoByte;       // posicao no texto original
        int posicaoCaractere;  // conta caracteres, nao bytes
        std::string trecho;
    };

private:
    struct Segmento
    {
        std::vector<uint32_t> codigos;
        int offset;
    };

    std::string padrao;
    bool ignorarMaiusculas;

    static void decodificarUTF8(const std::string& texto,
                                std::vector<uint32_t>& codigos,
                                std::vector<int>& posBytes,
                                bool minusculas);
    static uint32_t paraMinusculaCP(uint32_t cp);

    static std::vector<int> construirLPS(const std::vector<uint32_t>& seg);
    static std::vector<int> buscarKMP(const std::vector<uint32_t>& texto,
                                      const std::vector<uint32_t>& seg);

public:
    explicit Wildcard(bool ignorarMaiusculas = true);
    Wildcard(const std::string& padrao, bool ignorarMaiusculas = true);

    void setPadrao(const std::string& novoPadrao);
    void setIgnorarMaiusculas(bool ignorar);

    const std::string& getPadrao() const;
    bool getIgnorarMaiusculas() const;

    std::vector<Ocorrencia> buscar(const std::string& texto) const;
};

#endif