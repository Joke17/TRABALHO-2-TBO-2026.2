#ifndef KMP_HPP
#define KMP_HPP

#include <string>
#include <vector>

class KMP
{
private:
    std::string padrao;
    std::string padraoBusca;
    std::vector<int> lps; // prefixos que tambem aparecem como sufixos
    bool ignorarMaiusculas;

    void construirLPS();

    static std::string paraMinusculasUTF8(const std::string& s);

public:
    explicit KMP(bool ignorarMaiusculas = true);
    KMP(const std::string& padrao, bool ignorarMaiusculas = true);

    void setPadrao(const std::string& novoPadrao);

    void setIgnorarMaiusculas(bool ignorar);

    const std::string& getPadrao() const;
    const std::vector<int>& getLPS() const;
    bool getIgnorarMaiusculas() const;

    std::vector<int> buscar(const std::string& texto) const;

    static std::string lerArquivoTexto(const std::string& nomeArquivo);
};

#endif