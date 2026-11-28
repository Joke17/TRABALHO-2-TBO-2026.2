#include "wildcard.hpp"

using namespace std;

Wildcard::Wildcard(bool ignorarMaiusculas)
    : ignorarMaiusculas(ignorarMaiusculas)
{
}

Wildcard::Wildcard(const string& padrao, bool ignorarMaiusculas)
    : padrao(padrao), ignorarMaiusculas(ignorarMaiusculas)
{
}

void Wildcard::setPadrao(const string& novoPadrao)
{
    padrao = novoPadrao;
}

void Wildcard::setIgnorarMaiusculas(bool ignorar)
{
    ignorarMaiusculas = ignorar;
}

const string& Wildcard::getPadrao() const
{
    return padrao;
}

bool Wildcard::getIgnorarMaiusculas() const
{
    return ignorarMaiusculas;
}

uint32_t Wildcard::paraMinusculaCP(uint32_t cp)
{
    if (cp >= 'A' && cp <= 'Z') return cp + 32;
    if (cp >= 0xC0 && cp <= 0xDE && cp != 0xD7) return cp + 0x20;
    return cp;
}

void Wildcard::decodificarUTF8(const string& texto,
                               vector<uint32_t>& codigos,
                               vector<int>& posBytes,
                               bool minusculas)
{
    codigos.clear();
    posBytes.clear();

    size_t i = 0;
    size_t n = texto.size();

    while (i < n)
    {
        posBytes.push_back(static_cast<int>(i));
        unsigned char b0 = static_cast<unsigned char>(texto[i]);
        uint32_t cp = b0;

        if (b0 < 0x80)
        {
            i += 1;
        }
        // um caractere pode ocupar mais de um byte em utf-8
        else if ((b0 & 0xE0) == 0xC0 && i + 1 < n)
        {
            unsigned char b1 = static_cast<unsigned char>(texto[i + 1]);
            cp = ((b0 & 0x1F) << 6) | (b1 & 0x3F);
            i += 2;
        }
        else if ((b0 & 0xF0) == 0xE0 && i + 2 < n)
        {
            unsigned char b1 = static_cast<unsigned char>(texto[i + 1]);
            unsigned char b2 = static_cast<unsigned char>(texto[i + 2]);
            cp = ((b0 & 0x0F) << 12) | ((b1 & 0x3F) << 6) | (b2 & 0x3F);
            i += 3;
        }
        else if ((b0 & 0xF8) == 0xF0 && i + 3 < n)
        {
            unsigned char b1 = static_cast<unsigned char>(texto[i + 1]);
            unsigned char b2 = static_cast<unsigned char>(texto[i + 2]);
            unsigned char b3 = static_cast<unsigned char>(texto[i + 3]);
            cp = ((b0 & 0x07) << 18) | ((b1 & 0x3F) << 12) | ((b2 & 0x3F) << 6) | (b3 & 0x3F);
            i += 4;
        }
        else
        {
            i += 1;
        }

        if (minusculas) cp = paraMinusculaCP(cp);
        codigos.push_back(cp);
    }

    posBytes.push_back(static_cast<int>(n));
}

vector<int> Wildcard::construirLPS(const vector<uint32_t>& seg)
{
    int m = static_cast<int>(seg.size());
    vector<int> lps(m, 0);

    int tam = 0;
    int i = 1;

    while (i < m)
    {
        if (seg[i] == seg[tam])
        {
            tam++;
            lps[i] = tam;
            i++;
        }
        else if (tam != 0)
        {
            tam = lps[tam - 1];
        }
        else
        {
            lps[i] = 0;
            i++;
        }
    }

    return lps;
}

vector<int> Wildcard::buscarKMP(const vector<uint32_t>& texto,
                                const vector<uint32_t>& seg)
{
    vector<int> ocorrencias;
    int n = static_cast<int>(texto.size());
    int m = static_cast<int>(seg.size());

    if (m == 0 || m > n) return ocorrencias;

    vector<int> lps = construirLPS(seg);
    int i = 0;
    int j = 0;

    while (i < n)
    {
        if (texto[i] == seg[j])
        {
            i++;
            j++;
            if (j == m)
            {
                ocorrencias.push_back(i - j);
                j = lps[j - 1];
            }
        }
        else if (j != 0)
        {
            j = lps[j - 1];
        }
        else
        {
            i++;
        }
    }

    return ocorrencias;
}

vector<Wildcard::Ocorrencia> Wildcard::buscar(const string& texto) const
{
    vector<Ocorrencia> resultado;
    if (padrao.empty() || texto.empty()) return resultado;

    vector<uint32_t> textoCP, padraoCP;
    vector<int> textoBytes, padraoBytes;

    decodificarUTF8(texto, textoCP, textoBytes, ignorarMaiusculas);
    decodificarUTF8(padrao, padraoCP, padraoBytes, ignorarMaiusculas);

    // '*' vale por um caractere e separa os trechos fixos do padrao
    int n = static_cast<int>(textoCP.size());
    int m = static_cast<int>(padraoCP.size());
    if (m == 0 || m > n) return resultado;

    vector<Segmento> segmentos;
    int i = 0;
    while (i < m)
    {
        if (padraoCP[i] == '*')
        {
            i++;
            continue;
        }

        Segmento seg;
        seg.offset = i;
        while (i < m && padraoCP[i] != '*')
        {
            seg.codigos.push_back(padraoCP[i]);
            i++;
        }
        segmentos.push_back(seg);
    }

    if (segmentos.empty())
    {
        for (int pos = 0; pos <= n - m; pos++)
        {
            int iniB = textoBytes[pos];
            int fimB = textoBytes[pos + m];
            resultado.push_back({iniB, pos, texto.substr(iniB, fimB - iniB)});
        }
        return resultado;
    }

    vector<int> contagem(n - m + 1, 0);

    for (const Segmento& seg : segmentos)
    {
        vector<int> posSeg = buscarKMP(textoCP, seg.codigos);
        for (int p : posSeg)
        {
            int inicio = p - seg.offset;
            if (inicio >= 0 && inicio <= n - m)
            {
                contagem[inicio]++;
            }
        }
    }

    int totalSeg = static_cast<int>(segmentos.size());
    for (int pos = 0; pos <= n - m; pos++)
    {
        if (contagem[pos] == totalSeg)
        {
            int iniB = textoBytes[pos];
            int fimB = textoBytes[pos + m];
            resultado.push_back({iniB, pos, texto.substr(iniB, fimB - iniB)});
        }
    }

    return resultado;
}