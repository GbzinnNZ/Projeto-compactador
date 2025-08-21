#include <stdio.h>
#include <stdlib.h>
//#include <string.h>
#include <time.h>

// Garante que não haja padding nos structs
#pragma pack(1)

// Dimensões máximas da imagem
#define LARGURA_MAXIMA 1024
#define ALTURA_MAXIMA 1024

// Estrutura de um pixel RGB (1 byte para cada canal)
typedef struct {
    unsigned char azul;
    unsigned char verde;
    unsigned char vermelho;
} Pixel;

// Matriz da imagem original e reconstruída
Pixel imagem[ALTURA_MAXIMA][LARGURA_MAXIMA];

// Vetores que armazenam os componentes RGB após compactação
unsigned char vetorR[LARGURA_MAXIMA * ALTURA_MAXIMA];
unsigned char vetorG[LARGURA_MAXIMA * ALTURA_MAXIMA];
unsigned char vetorB[LARGURA_MAXIMA * ALTURA_MAXIMA];

// Cabeçalho do arquivo BMP guarda os 54 bytes do 
unsigned char cabecalho[54];

// Variáveis globais
int largura, altura, padding; //padding bytes de preenchimento no final de cada linha do BMP.
int total_pixels = 0;
int contador_descompactar = 0;

// Função de compactação recursiva
void compactar(int ini_linha, int fim_linha, int ini_coluna, int fim_coluna) { 
    int linhas = fim_linha - ini_linha + 1;
    int colunas = fim_coluna - ini_coluna + 1;
// Salva o pixel central do quadrante nos vetores RGB. 
//Divide recursivamente a imagem em 4 quadrantes até o tamanho ser ≤ 3x3. Quando isso ocorre:


    // Se o bloco for pequeno, salva o pixel central
    if (linhas <= 3 || colunas <= 3) {
        int meio_linha = (ini_linha + fim_linha) / 2;
        int meio_coluna = (ini_coluna + fim_coluna) / 2;
        Pixel p = imagem[meio_linha][meio_coluna];

        vetorR[total_pixels] = p.vermelho;
        vetorG[total_pixels] = p.verde;
        vetorB[total_pixels] = p.azul;
        total_pixels++;
        return;
    }

    // Divide em 4 quadrantes e chama recursivamente
    int meio_linha = (ini_linha + fim_linha) / 2;
    int meio_coluna = (ini_coluna + fim_coluna) / 2;

    compactar(ini_linha, meio_linha, ini_coluna, meio_coluna);               // superior esquerdo
    compactar(ini_linha, meio_linha, meio_coluna + 1, fim_coluna);          // superior direito
    compactar(meio_linha + 1, fim_linha, ini_coluna, meio_coluna);          // inferior esquerdo
    compactar(meio_linha + 1, fim_linha, meio_coluna + 1, fim_coluna);      // inferior direito
}

// Função de descompactação recursiva
void descompactar(int ini_linha, int fim_linha, int ini_coluna, int fim_coluna) {
    int linhas = fim_linha - ini_linha + 1;
    int colunas = fim_coluna - ini_coluna + 1;
  //Para quadrantes pequenos (≤ 3x3), preenche todos os pixels com a mesma cor, lida dos vetores.
  //Caso contrário, divide em 4 partes recursivamente.

    // Se o bloco for pequeno, preenche com a mesma cor
    if (linhas <= 3 || colunas <= 3) {
        Pixel p;
        p.vermelho = vetorR[contador_descompactar];
        p.verde = vetorG[contador_descompactar];
        p.azul = vetorB[contador_descompactar];
        contador_descompactar++;

        for (int i = ini_linha; i <= fim_linha; i++) {
            for (int j = ini_coluna; j <= fim_coluna; j++) {
                imagem[i][j] = p;
            }
        }
        return;
    }

    // Divide em 4 quadrantes e chama recursivamente
    int meio_linha = (ini_linha + fim_linha) / 2;
    int meio_coluna = (ini_coluna + fim_coluna) / 2;

    descompactar(ini_linha, meio_linha, ini_coluna, meio_coluna);
    descompactar(ini_linha, meio_linha, meio_coluna + 1, fim_coluna);
    descompactar(meio_linha + 1, fim_linha, ini_coluna, meio_coluna);
    descompactar(meio_linha + 1, fim_linha, meio_coluna + 1, fim_coluna);
}

// Função principal
int main() {
    // Variáveis de tempo e estatísticas
    clock_t inicio_compactacao, fim_compactacao;
    clock_t inicio_descompactacao, fim_descompactacao;
    double tempo_compactacao, tempo_descompactacao;
    long tamanho_original, tamanho_compactado;
    double taxa_compressao;

    // Leitura da imagem original
    FILE *entrada = fopen("imagemOriginal.bmp", "rb");
    if (!entrada) {
        printf("Erro ao abrir imagemOriginal.bmp\n");
        return -1;
    }

    fread(cabecalho, sizeof(unsigned char), 54, entrada);
    largura = *(int*)&cabecalho[18];
    altura = *(int*)&cabecalho[22];
    padding = (4 - (largura * 3) % 4) % 4;

    for (int i = altura - 1; i >= 0; i--) {
        for (int j = 0; j < largura; j++) {
            fread(&imagem[i][j], sizeof(Pixel), 1, entrada);
        }
        fseek(entrada, padding, SEEK_CUR);
    }
    fclose(entrada);

    // Compactação da imagem
    inicio_compactacao = clock();
    compactar(0, altura - 1, 0, largura - 1);
    fim_compactacao = clock();
    tempo_compactacao = (double)(fim_compactacao - inicio_compactacao) / CLOCKS_PER_SEC;

    FILE *compactado = fopen("imagemCompactada.zmp", "wb");
    if (!compactado) {
        printf("Erro ao criar imagemCompactada.zmp\n");
        return -1;
    }

    fwrite(cabecalho, sizeof(unsigned char), 54, compactado);
    for (int i = 0; i < total_pixels; i++) {
        fputc(vetorR[i], compactado);
        fputc(vetorG[i], compactado);
        fputc(vetorB[i], compactado);
    }
    fclose(compactado);

    // Tamanhos dos arquivos
    entrada = fopen("imagemOriginal.bmp", "rb");
    fseek(entrada, 0, SEEK_END);
    tamanho_original = ftell(entrada);
    fclose(entrada);

    compactado = fopen("imagemCompactada.zmp", "rb");
    fseek(compactado, 0, SEEK_END);
    tamanho_compactado = ftell(compactado);
    fclose(compactado);

    taxa_compressao = (double)tamanho_original / tamanho_compactado;

    // Leitura da imagem compactada
    FILE *comp = fopen("imagemCompactada.zmp", "rb");
    if (!comp) {
        printf("Erro ao abrir imagemCompactada.zmp\n");
        return -1;
    }

    fread(cabecalho, sizeof(unsigned char), 54, comp);
    largura = *(int*)&cabecalho[18];
    altura = *(int*)&cabecalho[22];
    padding = (4 - (largura * 3) % 4) % 4;

    int i = 0;
    while (!feof(comp)) {
        if (fread(&vetorR[i], sizeof(unsigned char), 1, comp) != 1) break;
        if (fread(&vetorG[i], sizeof(unsigned char), 1, comp) != 1) break;
        if (fread(&vetorB[i], sizeof(unsigned char), 1, comp) != 1) break;
        i++;
    }
    fclose(comp);

    // Descompactação da imagem
    contador_descompactar = 0;
    inicio_descompactacao = clock();
    descompactar(0, altura - 1, 0, largura - 1);
    fim_descompactacao = clock();
    tempo_descompactacao = (double)(fim_descompactacao - inicio_descompactacao) / CLOCKS_PER_SEC;

    FILE *saida = fopen("imagemDescompactada.bmp", "wb");
    if (!saida) {
        printf("Erro ao criar imagemDescompactada.bmp\n");
        return -1;
    }

    fwrite(cabecalho, sizeof(unsigned char), 54, saida);
    for (int i = altura - 1; i >= 0; i--) {
        for (int j = 0; j < largura; j++) {
            fwrite(&imagem[i][j], sizeof(Pixel), 1, saida);
        }
        for (int p = 0; p < padding; p++) {
            fputc(0x00, saida);
        }
    }
    fclose(saida);

    // Tamanho da imagem descompactada
    FILE *descompactada = fopen("imagemDescompactada.bmp", "rb");
    fseek(descompactada, 0, SEEK_END);
    long tamanho_descompactado = ftell(descompactada);
    fclose(descompactada);

    // Porcentagem de compressão
    double porcentagem_compactacao = 100.0 * (tamanho_original - tamanho_compactado) / tamanho_original;

    // Relatório final
    printf("\nCompactação e descompactação concluídas!\n");
    printf("Imagem original: imagemOriginal.bmp\n");
    printf("Imagem compactada: imagemCompactada.zmp\n");
    printf("Imagem descompactada: imagemDescompactada.bmp\n");
    printf("Tamanho original: %ld bytes\n", tamanho_original);
    printf("Tamanho compactado: %ld bytes\n", tamanho_compactado);
    printf("Tamanho descompactado: %ld bytes\n", tamanho_descompactado);
    printf("Porcentagem de compactação: %.2f%%\n", porcentagem_compactacao);
    printf("Tempo de compactação: %.4f segundos\n", tempo_compactacao);
    printf("Tempo de descompactação: %.4f segundos\n", tempo_descompactacao);
    printf("\nIntegrantes do grupo:\n");
    printf("- Joao Vitor Fernandes Messias (RA: 10723552)\n");
    printf("- Gabriel Pissoli Padrao  (RA: 10723368)\n");

    return 0;
}
