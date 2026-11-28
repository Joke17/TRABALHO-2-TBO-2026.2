#include "corretor.hpp"

#include <cstdlib>
#include <fstream>

using namespace std;

CorretorOrtografico::CorretorOrtografico()
{
    limpar();
}

void CorretorOrtografico::limpar()
{
    nos.clear();
    nos.push_back(NoTrie());
    palavras.clear();
    palavrasCP.clear();
}

string CorretorOrtografico::paraMinusculasUTF8(const string& s)
{
    string res = s;

    for (size_t i = 0; i < res.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(res[i]);

        if (c >= 'A' && c <= 'Z')
        {
            res[i] = static_cast<char>(c + 32);
        }
        else if (c == 0xC3 && i + 1 < res.size())
        {
            unsigned char prox = static_cast<unsigned char>(res[i + 1]);
            if (prox >= 0x80 && prox <= 0x9E && prox != 0x97)
            {
                res[i + 1] = static_cast<char>(prox + 0x20);
            }
            i++;
        }
    }

    return res;
}

vector<uint32_t> CorretorOrtografico::paraCodepointsUTF8(const string& s)
{
    vector<uint32_t> cps;
    size_t i = 0;
    size_t n = s.size();

    while (i < n)
    {
        unsigned char b0 = static_cast<unsigned char>(s[i]);
        uint32_t cp = b0;

        if (b0 < 0x80)
        {
            i += 1;
        }
        else if ((b0 & 0xE0) == 0xC0 && i + 1 < n)
        {
            unsigned char b1 = static_cast<unsigned char>(s[i + 1]);
            cp = ((b0 & 0x1F) << 6) | (b1 & 0x3F);
            i += 2;
        }
        else if ((b0 & 0xF0) == 0xE0 && i + 2 < n)
        {
            unsigned char b1 = static_cast<unsigned char>(s[i + 1]);
            unsigned char b2 = static_cast<unsigned char>(s[i + 2]);
            cp = ((b0 & 0x0F) << 12) | ((b1 & 0x3F) << 6) | (b2 & 0x3F);
            i += 3;
        }
        else if ((b0 & 0xF8) == 0xF0 && i + 3 < n)
        {
            unsigned char b1 = static_cast<unsigned char>(s[i + 1]);
            unsigned char b2 = static_cast<unsigned char>(s[i + 2]);
            unsigned char b3 = static_cast<unsigned char>(s[i + 3]);
            cp = ((b0 & 0x07) << 18) | ((b1 & 0x3F) << 12) | ((b2 & 0x3F) << 6) | (b3 & 0x3F);
            i += 4;
        }
        else
        {
            i += 1;
        }

        cps.push_back(cp);
    }

    return cps;
}

bool CorretorOrtografico::ehLetraCP(uint32_t cp)
{
    if ((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z')) return true;
    if (cp >= 0xC0 && cp <= 0xFF && cp != 0xD7 && cp != 0xF7) return true;
    return false;
}

void CorretorOrtografico::inserirNaTrie(const string& palavraNorm)
{
    int atual = 0;
    for (unsigned char c : palavraNorm)
    {
        int proximo = -1;
        for (const Aresta& a : nos[atual].filhos)
        {
            if (a.byte == c)
            {
                proximo = a.destino;
                break;
            }
        }

        if (proximo == -1)
        {
            proximo = static_cast<int>(nos.size());
            nos[atual].filhos.push_back({c, proximo});
            nos.push_back(NoTrie());
        }
        atual = proximo;
    }

    if (!nos[atual].fimPalavra)
    {
        nos[atual].fimPalavra = true;
        palavras.push_back(palavraNorm);
        palavrasCP.push_back(paraCodepointsUTF8(palavraNorm));
    }
}

void CorretorOrtografico::adicionarPalavra(const string& palavra)
{
    if (palavra.empty()) return;
    inserirNaTrie(paraMinusculasUTF8(palavra));
}

bool CorretorOrtografico::carregarDicionarioArquivo(const string& nomeArquivo)
{
    ifstream arquivo(nomeArquivo);
    if (!arquivo.is_open()) return false;

    limpar();
    string linha;
    while (getline(arquivo, linha))
    {
        while (!linha.empty() && (linha.back() == '\r' || linha.back() == ' ' || linha.back() == '\t'))
        {
            linha.pop_back();
        }
        size_t ini = 0;
        while (ini < linha.size() && (linha[ini] == ' ' || linha[ini] == '\t'))
        {
            ini++;
        }
        if (ini < linha.size())
        {
            adicionarPalavra(linha.substr(ini));
        }
    }

    return !palavras.empty();
}

void CorretorOrtografico::carregarDicionarioBasico()
{
    limpar();

    static const char* base[] = {
        "a", "à", "adora", "adorada", "algoritmo", "amada", "américa", "amor", "amores",
        "ao", "as", "belo", "berço", "bosques", "brado", "braço", "brasil", "brilhou",
        "busca", "campos", "casa", "céu", "clava", "código", "colosso", "com", "computação",
        "conquistar", "conseguimos", "cruzeiro", "da", "de", "deitado", "desafia", "desce",
        "dessa", "deste", "diga", "do", "dos", "e", "em", "entre", "ergues", "és", "esperança",
        "espelha", "esplêndido", "estrelado", "eternamente", "eterno", "filho", "filhos",
        "flâmula", "florão", "flores", "foge", "formoso", "forte", "fúlgidos", "fulguras",
        "futuro", "garrida", "gentil", "gigante", "glória", "grandeza", "heróico", "idolatrada",
        "igualdade", "iluminado", "imagem", "impávido", "instante", "intenso", "ipiranga",
        "justiça", "lábaro", "liberdade", "límpido", "lindos", "luta", "luz", "mãe", "mais",
        "mar", "margens", "mas", "mil", "morte", "mundo", "não", "natureza", "nem", "nesse",
        "no", "nossa", "nosso", "nossos", "novo", "o", "ó", "ordenação", "ostentas", "outras",
        "ouviram", "palavra", "palavras", "passado", "pátria", "paz", "peito", "pela", "penhor",
        "plácidas", "povo", "profundo", "projeto", "própria", "que", "quem", "raio", "raios",
        "resplandece", "retumbante", "risonho", "risonhos", "salve", "se", "seio", "seja",
        "símbolo", "sol", "solo", "som", "sonho", "te", "têm", "teme", "terra", "teu", "teus",
        "texto", "tu", "um", "verás", "verde-louro", "vida", "vívido"
    };

    for (const char* p : base)
    {
        adicionarPalavra(p);
    }
}

size_t CorretorOrtografico::tamanhoDicionario() const
{
    return palavras.size();
}

bool CorretorOrtografico::existeNoDicionario(const string& palavra) const
{
    if (palavra.empty()) return false;

    string norm = paraMinusculasUTF8(palavra);
    int atual = 0;

    for (unsigned char c : norm)
    {
        int proximo = -1;
        for (const Aresta& a : nos[atual].filhos)
        {
            if (a.byte == c)
            {
                proximo = a.destino;
                break;
            }
        }
        if (proximo == -1) return false;
        atual = proximo;
    }

    return nos[atual].fimPalavra;
}

vector<CorretorOrtografico::ErroOrtografico> CorretorOrtografico::encontrarErros(const string& texto) const
{
    vector<ErroOrtografico> erros;
    size_t i = 0;
    size_t n = texto.size();
    int linha = 1;

    while (i < n)
    {
        size_t inicioChar = i;
        unsigned char b0 = static_cast<unsigned char>(texto[i]);
        uint32_t cp = b0;
        size_t tamChar = 1;

        if (b0 < 0x80)
        {
            tamChar = 1;
        }
        else if ((b0 & 0xE0) == 0xC0 && i + 1 < n)
        {
            cp = ((b0 & 0x1F) << 6) | (static_cast<unsigned char>(texto[i + 1]) & 0x3F);
            tamChar = 2;
        }
        else if ((b0 & 0xF0) == 0xE0 && i + 2 < n)
        {
            cp = ((b0 & 0x0F) << 12)
               | ((static_cast<unsigned char>(texto[i + 1]) & 0x3F) << 6)
               | (static_cast<unsigned char>(texto[i + 2]) & 0x3F);
            tamChar = 3;
        }
        else if ((b0 & 0xF8) == 0xF0 && i + 3 < n)
        {
            cp = ((b0 & 0x07) << 18)
               | ((static_cast<unsigned char>(texto[i + 1]) & 0x3F) << 12)
               | ((static_cast<unsigned char>(texto[i + 2]) & 0x3F) << 6)
               | (static_cast<unsigned char>(texto[i + 3]) & 0x3F);
            tamChar = 4;
        }

        if (cp == '\n')
        {
            linha++;
            i += tamChar;
            continue;
        }

        if (!ehLetraCP(cp))
        {
            i += tamChar;
            continue;
        }

        size_t inicioPalavra = inicioChar;
        int linhaPalavra = linha;
        i += tamChar;

        while (i < n)
        {
            unsigned char cb = static_cast<unsigned char>(texto[i]);
            uint32_t proxCP = cb;
            size_t proxTam = 1;

            if (cb < 0x80)
            {
                proxTam = 1;
            }
            else if ((cb & 0xE0) == 0xC0 && i + 1 < n)
            {
                proxCP = ((cb & 0x1F) << 6) | (static_cast<unsigned char>(texto[i + 1]) & 0x3F);
                proxTam = 2;
            }
            else if ((cb & 0xF0) == 0xE0 && i + 2 < n)
            {
                proxCP = ((cb & 0x0F) << 12)
                       | ((static_cast<unsigned char>(texto[i + 1]) & 0x3F) << 6)
                       | (static_cast<unsigned char>(texto[i + 2]) & 0x3F);
                proxTam = 3;
            }
            else if ((cb & 0xF8) == 0xF0 && i + 3 < n)
            {
                proxCP = ((cb & 0x07) << 18)
                       | ((static_cast<unsigned char>(texto[i + 1]) & 0x3F) << 12)
                       | ((static_cast<unsigned char>(texto[i + 2]) & 0x3F) << 6)
                       | (static_cast<unsigned char>(texto[i + 3]) & 0x3F);
                proxTam = 4;
            }

            if (ehLetraCP(proxCP))
            {
                i += proxTam;
            }
                // mantem o hifen se depois dele vier outra letra
            else if (proxCP == '-' && i + 1 < n)
            {
                unsigned char nb = static_cast<unsigned char>(texto[i + 1]);
                uint32_t nextCP = nb;
                if ((nb & 0xE0) == 0xC0 && i + 2 < n)
                {
                    nextCP = ((nb & 0x1F) << 6) | (static_cast<unsigned char>(texto[i + 2]) & 0x3F);
                }
                if (ehLetraCP(nextCP))
                {
                    i += 1;
                }
                else
                {
                    break;
                }
            }
            else
            {
                break;
            }
        }

        string original = texto.substr(inicioPalavra, i - inicioPalavra);
        string norm = paraMinusculasUTF8(original);

        if (!existeNoDicionario(norm))
        {
            erros.push_back({original, norm, linhaPalavra, static_cast<int>(inicioPalavra)});
        }
    }

    return erros;
}

int CorretorOrtografico::distanciaLevenshtein(const vector<uint32_t>& a,
                                              const vector<uint32_t>& b)
{
    // so guardamos a linha atual e a anterior da matriz
    size_t n = a.size();
    size_t m = b.size();

    if (n == 0) return static_cast<int>(m);
    if (m == 0) return static_cast<int>(n);

    vector<int> anterior(m + 1);
    vector<int> atual(m + 1);

    for (size_t j = 0; j <= m; j++) anterior[j] = static_cast<int>(j);

    for (size_t i = 1; i <= n; i++)
    {
        atual[0] = static_cast<int>(i);
        for (size_t j = 1; j <= m; j++)
        {
            int custo = (a[i - 1] == b[j - 1]) ? 0 : 1;
            int del = anterior[j] + 1;
            int ins = atual[j - 1] + 1;
            int sub = anterior[j - 1] + custo;

            int menor = del < ins ? del : ins;
            if (sub < menor) menor = sub;
            atual[j] = menor;
        }
        anterior.swap(atual);
    }

    return anterior[m];
}

void CorretorOrtografico::intercalarSugestoes(vector<Sugestao>& lista,
                                              int esq,
                                              int meio,
                                              int dir)
{
    int n1 = meio - esq + 1;
    int n2 = dir - meio;

    vector<Sugestao> L(n1), R(n2);
    for (int i = 0; i < n1; i++) L[i] = lista[esq + i];
    for (int j = 0; j < n2; j++) R[j] = lista[meio + 1 + j];

    int i = 0, j = 0, k = esq;

    while (i < n1 && j < n2)
    {
        bool lMenor = (L[i].distancia < R[j].distancia) ||
                      (L[i].distancia == R[j].distancia && L[i].palavra < R[j].palavra);

        if (lMenor) lista[k++] = L[i++];
        else        lista[k++] = R[j++];
    }

    while (i < n1) lista[k++] = L[i++];
    while (j < n2) lista[k++] = R[j++];
}

void CorretorOrtografico::mergeSortSugestoes(vector<Sugestao>& lista, int esq, int dir)
{
    if (esq >= dir) return;
    int meio = esq + (dir - esq) / 2;
    mergeSortSugestoes(lista, esq, meio);
    mergeSortSugestoes(lista, meio + 1, dir);
    intercalarSugestoes(lista, esq, meio, dir);
}

vector<CorretorOrtografico::Sugestao> CorretorOrtografico::sugerirCorrecoes(
    const string& palavraErrada,
    int maxSugestoes,
    int distanciaMaxima) const
{
    vector<Sugestao> candidatas;
    if (palavraErrada.empty() || maxSugestoes <= 0) return candidatas;

    string norm = paraMinusculasUTF8(palavraErrada);
    vector<uint32_t> alvoCP = paraCodepointsUTF8(norm);
    int tamAlvo = static_cast<int>(alvoCP.size());

    for (size_t i = 0; i < palavras.size(); i++)
    {
        int tamDic = static_cast<int>(palavrasCP[i].size());

        if (abs(tamAlvo - tamDic) > distanciaMaxima) continue;

        int dist = distanciaLevenshtein(alvoCP, palavrasCP[i]);
        if (dist <= distanciaMaxima)
        {
            candidatas.push_back({palavras[i], dist});
        }
    }

    if (!candidatas.empty())
    {
        mergeSortSugestoes(candidatas, 0, static_cast<int>(candidatas.size()) - 1);
    }

    if (static_cast<int>(candidatas.size()) > maxSugestoes)
    {
        candidatas.resize(maxSugestoes);
    }

    return candidatas;

    
}

string CorretorOrtografico::marcarErrosNoTexto(
    const string& texto,
    const vector<ErroOrtografico>& erros)
{
    if (erros.empty()) return texto;

    string marcado;
    marcado.reserve(texto.size() + erros.size() * 2);

    size_t cursor = 0;
    for (const ErroOrtografico& erro : erros)
    {
        size_t pos = static_cast<size_t>(erro.posicaoByte);
        size_t tam = erro.palavraOriginal.size();

        if (pos >= cursor && pos + tam <= texto.size())
        {
            marcado.append(texto, cursor, pos - cursor);
            marcado.push_back('[');
            marcado.append(texto, pos, tam);
            marcado.push_back(']');
            cursor = pos + tam;
        }
    }

    if (cursor < texto.size())
    {
        marcado.append(texto, cursor, texto.size() - cursor);
    }

    return marcado;
}