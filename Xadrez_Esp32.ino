#include "BluetoothSerial.h"
typedef uint64_t U64;  //bitboard, que vai ser usado para representar o tabuleiro.

const U64 COLUNA_A = 0x0101010101010101ULL;  //deixa coluna de a fixa, que na frente vai ser usada para delimitar os limítes do tabueliro e limitar os movimento do cavalo.
const U64 QUINTA_FILEIRA = 0xff00000000ULL;  //representa a quinta fileira, que na frente vai ser usada para lances como o en-passant.

#define set_bit(b, i) ((b) |= (1ULL << i))     //liga um bit, usado para falar ao programa onde a casa foi.
#define get_bit(b, i) ((b) & (1ULL << i))      //verifica se a casa está ocupada.
#define clear_bit(b, i) ((b) &= ~(1ULL << i))  //desliga um bit, usado para remover a peça da casa.
#define get_LSB(b) (__builtin_ctzll(b))        //encontra a próxima peça, além de contar quantos zeros existem antes do primeiro bit ligado.

//Represenação das peças.
U64 PB = 0x000000000000FF00ULL;
U64 CB = 0x0000000000000042ULL;
U64 BB = 0x0000000000000024ULL;
U64 TB = 0x0000000000000081ULL;
U64 DB = 0x0000000000000008ULL;
U64 RB = 0x0000000000000010ULL;

U64 PP = 0x00FF000000000000ULL;
U64 CP = 0x4200000000000000ULL;
U64 BP = 0x2400000000000000ULL;
U64 TP = 0x8100000000000000ULL;
U64 DP = 0x0800000000000000ULL;
U64 RP = 0x1000000000000000ULL;

BluetoothSerial SerialBT;

void enviarMensagem(String mensagem){

  Serial.println(mensagem);

  if (SerialBT.hasClient()) {
    SerialBT.println(mensagem);
  }
}

// Estrutura simples para mapear palavras-chave para caracteres
struct MapaToken {
  const char* palavra;
  char valor;
};

// Tabela de conversão (todas em minúsculas, incluindo variações de reconhecimento de voz)
const MapaToken dicionario[] = {
  // Colunas (Alfabeto Fonético)
  { "ana", 'a' },
  { "anna", 'a' },
  { "bela", 'b' },
  { "bella", 'b' },
  { "bispo", 'b'},
  { "césar", 'c' },
  { "cesar", 'c' },
  { "cavalo", 'c'},
  { "davi", 'd' },
  { "david", 'd' },
  { "dama", 'd'},
  { "rainha", 'd'},
  { "eva", 'e' },
  { "éva", 'e' },
  { "erva", 'e' },
  { "félix", 'f' },
  { "felix", 'f' },
  { "gustavo", 'g' },
  { "héctor", 'h' },
  { "hector", 'h' },
  { "eitor", 'h' },
  { "heitor", 'h' },
  { "torre", 't'},

  // Números
  { "um", '1' },
  { "uma", '1' },
  { "1", '1' },
  { "dois", '2' },
  { "duas", '2' },
  { "2", '2' },
  { "tres", '3' },
  { "três", '3' },
  { "3", '3' },
  { "quatro", '4' },
  { "4", '4' },
  { "cinco", '5' },
  { "5", '5' },
  { "seis", '6' },
  { "meia", '6' },
  { "6", '6' },
  { "sete", '7' },
  { "7", '7' },
  { "oito", '8' },
  { "8", '8' }
};

int enPassant = -1;//variável global do enPassant

//Variáveis globais para possibilitar o roque.
bool reiBrancoMoveu = false;
bool reiPretoMoveu = false;

bool torreA1Moveu = false;
bool torreH1Moveu = false;

bool torreA8Moveu = false;
bool torreH8Moveu = false;

//Variável global do status da partida.
bool partidaEncerrada = false;

//Variável global que identifica de quem é a vez.
bool vezDasBrancas = true;

U64 ocupadas()  //Representar as peças como casas ocupadas.
{
  return PB | CB | BB | TB | DB | RB | PP | CP | BP | TP | DP | RP;
}

void ReiniciarPartida() //Função para o usuário poder reiniciar a partida.
{
    // Peças brancas
    PB = 0x000000000000FF00ULL;
    CB = 0x0000000000000042ULL;
    BB = 0x0000000000000024ULL;
    TB = 0x0000000000000081ULL;
    DB = 0x0000000000000008ULL;
    RB = 0x0000000000000010ULL;

    // Peças pretas
    PP = 0x00FF000000000000ULL;
    CP = 0x4200000000000000ULL;
    BP = 0x2400000000000000ULL;
    TP = 0x8100000000000000ULL;
    DP = 0x0800000000000000ULL;
    RP = 0x1000000000000000ULL;

    // Estados especiais
    enPassant = -1;

    reiBrancoMoveu = false;
    reiPretoMoveu = false;

    torreA1Moveu = false;
    torreH1Moveu = false;

    torreA8Moveu = false;
    torreH8Moveu = false;

    partidaEncerrada = false;

    vezDasBrancas = true;

    enviarMensagem("Nova partida iniciada!");
    printposicao();
}

int coordenada(char coor[3]) {
  int res = 0;
  switch (coor[0]) {
    case 'a':
      res = 0;
      break;

    case 'b':
      res = 1;
      break;

    case 'c':
      res = 2;
      break;

    case 'd':
      res = 3;
      break;

    case 'e':
      res = 4;
      break;

    case 'f':
      res = 5;
      break;

    case 'g':
      res = 6;
      break;

    case 'h':
      res = 7;
      break;
  }

  switch (coor[1]) {
    case '1':
      res = res + 0;
      break;

    case '2':
      res = res + 8;
      break;

    case '3':
      res = res + 16;
      break;

    case '4':
      res = res + 24;
      break;

    case '5':
      res = res + 32;
      break;

    case '6':
      res = res + 40;
      break;

    case '7':
      res = res + 48;
      break;

    case '8':
      res = res + 56;
      break;
  }
  return res;
}

char pieceAt(int casa)  //Função que troca números pelas representações das peças
{
  U64 mask = 1ULL << casa;

  if (PB & mask) return 'P';
  if (CB & mask) return 'N';
  if (BB & mask) return 'B';
  if (TB & mask) return 'R';
  if (DB & mask) return 'Q';
  if (RB & mask) return 'K';

  if (PP & mask) return 'p';
  if (CP & mask) return 'n';
  if (BP & mask) return 'b';
  if (TP & mask) return 'r';
  if (DP & mask) return 'q';
  if (RP & mask) return 'k';

  return '.';
}

int coluna(int casa) {
  return casa % 8;
}

int fileira(int casa) {
  return casa / 8;
}

const int TAMANHO_DICIONARIO = sizeof(dicionario) / sizeof(dicionario[0]);

// Função para normalizar o texto (minúsculas + acentos maiúsculos em UTF-8)
String normalizarTexto(String texto) {
  texto.toLowerCase();
  // O toLowerCase() do Arduino não converte acentos UTF-8, então fazemos manualmente:
  texto.replace("É", "é");
  texto.replace("Á", "á");
  texto.replace("Í", "í");
  texto.replace("Ó", "ó");
  texto.replace("Ú", "ú");
  texto.replace("Ã", "ã");
  texto.replace("Õ", "õ");
  texto.replace("Ê", "ê");
  texto.replace("Ô", "ô");
  texto.replace("Ç", "ç");
  return texto;
}

// Busca a palavra no dicionário e retorna o caractere correspondente (ou '\0' se não achar)
char buscarNoDicionario(const String& palavra) {
  for (int i = 0; i < TAMANHO_DICIONARIO; i++) {
    if (palavra.equals(dicionario[i].palavra)) {
      return dicionario[i].valor;
    }
  }
  return '\0';
}

// Função principal de conversão
String converterJogada(String textoRecebido) {
  textoRecebido = normalizarTexto(textoRecebido);
  textoRecebido.trim();  // Remove espaços extras no início e no fim

  String resultado = "";
  int inicio = 0;
  int espaco = textoRecebido.indexOf(' ');

  while (inicio < textoRecebido.length()) {
    String palavra;
    if (espaco == -1) {
      palavra = textoRecebido.substring(inicio);
      inicio = textoRecebido.length();
    } else {
      palavra = textoRecebido.substring(inicio, espaco);
      inicio = espaco + 1;
      espaco = textoRecebido.indexOf(' ', inicio);
    }

    palavra.trim();
    if (palavra.length() > 0) {
      Serial.print("Palavra=[");
      Serial.print(palavra);
      Serial.println("]");

      char token = buscarNoDicionario(palavra);
      if (token != '\0') {
        resultado += token;
      }
    }
  }

  return resultado;
}

// Validação opcional para saber se o formato final é válido (ex: "e2e4")
bool jogadaValida(const String& jogada) {
  if (jogada.length() != 5 && jogada.length() != 4) return false;
  if (jogada[0] < 'a' || jogada[0] > 'h') return false;
  if (jogada[1] < '1' || jogada[1] > '8') return false;
  if (jogada[2] < 'a' || jogada[2] > 'h') return false;
  if (jogada[3] < '1' || jogada[3] > '8') return false;
  if (jogada[4] != '\0' && jogada[4] != 'c' && jogada[4] != 'd' && jogada[4] != 'b' && jogada[4] != 't') return false;
  return true;
}

void PromocaoPeao(int destino, bool branco, char promocao)
  {
    if(branco){
        clear_bit(PB, destino);

        switch(promocao)
        {
            case 'D': set_bit(DB, destino); break;
            case 'T': set_bit(TB, destino); break;
            case 'B': set_bit(BB, destino); break;
            case 'C': set_bit(CB, destino); break;
            default:  set_bit(DB, destino);
        }
    }
    else
    {
        clear_bit(PP, destino);

        switch(promocao)
        {
            case 'D': set_bit(DP, destino); break;
            case 'T': set_bit(TP, destino); break;
            case 'B': set_bit(BP, destino); break;
            case 'C': set_bit(CP, destino); break;
            default:  set_bit(DP, destino);
        }
    }
}

int PosicaoRei(bool branco)
{
    U64 rei = branco ? RB : RP;

    if(rei)
        return get_LSB(rei);

    return -1;
}

bool ReiAtaca(int origem, int destino)
{
    int dc = abs(coluna(destino) - coluna(origem));
    int df = abs(fileira(destino) - fileira(origem));

    return dc <= 1 && df <= 1;
}

bool CavaloAtaca(int origem, int destino)
{
    int dc = abs(coluna(destino) - coluna(origem));
    int df = abs(fileira(destino) - fileira(origem));

    return (dc == 1 && df == 2) ||
           (dc == 2 && df == 1);
}

bool CasaAtacada(int casa, bool porBrancas)
{
    for(int i = 0; i < 64; i++)
    {
        char p = pieceAt(i);

        if(p == '.')
            continue;

        if(porBrancas)
        {
            switch(p)
            {
                case 'P':
                {
                    int dc = coluna(casa) - coluna(i);
                    int df = fileira(casa) - fileira(i);

                    if(abs(dc) == 1 && df == 1)
                        return true;

                    break;
                }

                case 'N':
                    if(CavaloAtaca(i, casa))
                        return true;
                    break;

                case 'B':
                    if(MovimentoBispo(i, casa))
                        return true;
                    break;

                case 'R':
                    if(MovimentoTorre(i, casa))
                        return true;
                    break;

                case 'Q':
                    if(MovimentoDama(i, casa))
                        return true;
                    break;

                case 'K':
                    if(ReiAtaca(i, casa))
                        return true;
                    break;
            }
        }
        else
        {
            switch(p)
            {
                case 'p':
                {
                    int dc = coluna(casa) - coluna(i);
                    int df = fileira(casa) - fileira(i);

                    if(abs(dc) == 1 && df == -1)
                        return true;

                    break;
                }

                case 'n':
                    if(CavaloAtaca(i, casa))
                        return true;
                    break;

                case 'b':
                    if(MovimentoBispo(i, casa))
                        return true;
                    break;

                case 'r':
                    if(MovimentoTorre(i, casa))
                        return true;
                    break;

                case 'q':
                    if(MovimentoDama(i, casa))
                        return true;
                    break;

                case 'k':
                    if(ReiAtaca(i, casa))
                        return true;
                    break;
            }
        }
    }

    return false;
}

bool EmXeque(bool branco)
{
    int rei = PosicaoRei(branco);

    if(branco)
        return CasaAtacada(rei, false);

    return CasaAtacada(rei, true);
}

bool MovimentoDeixaReiEmXeque(int origem, int destino)
{
    // Salvar estado atual

    U64 PB_old = PB;
    U64 CB_old = CB;
    U64 BB_old = BB;
    U64 TB_old = TB;
    U64 DB_old = DB;
    U64 RB_old = RB;

    U64 PP_old = PP;
    U64 CP_old = CP;
    U64 BP_old = BP;
    U64 TP_old = TP;
    U64 DP_old = DP;
    U64 RP_old = RP;

    char p = pieceAt(origem);

    // remover eventual peça capturada

    switch(pieceAt(destino))
    {
        case 'P': clear_bit(PB, destino); break;
        case 'N': clear_bit(CB, destino); break;
        case 'B': clear_bit(BB, destino); break;
        case 'R': clear_bit(TB, destino); break;
        case 'Q': clear_bit(DB, destino); break;
        case 'K': clear_bit(RB, destino); break;

        case 'p': clear_bit(PP, destino); break;
        case 'n': clear_bit(CP, destino); break;
        case 'b': clear_bit(BP, destino); break;
        case 'r': clear_bit(TP, destino); break;
        case 'q': clear_bit(DP, destino); break;
        case 'k': clear_bit(RP, destino); break;
    }

    // fazer movimento temporário

    switch(p)
    {
        case 'P':
            clear_bit(PB, origem);
            set_bit(PB, destino);
            break;

        case 'N':
            clear_bit(CB, origem);
            set_bit(CB, destino);
            break;

        case 'B':
            clear_bit(BB, origem);
            set_bit(BB, destino);
            break;

        case 'R':
            clear_bit(TB, origem);
            set_bit(TB, destino);
            break;

        case 'Q':
            clear_bit(DB, origem);
            set_bit(DB, destino);
            break;

        case 'K':
            clear_bit(RB, origem);
            set_bit(RB, destino);
            break;

        case 'p':
            clear_bit(PP, origem);
            set_bit(PP, destino);
            break;

        case 'n':
            clear_bit(CP, origem);
            set_bit(CP, destino);
            break;

        case 'b':
            clear_bit(BP, origem);
            set_bit(BP, destino);
            break;

        case 'r':
            clear_bit(TP, origem);
            set_bit(TP, destino);
            break;

        case 'q':
            clear_bit(DP, origem);
            set_bit(DP, destino);
            break;

        case 'k':
            clear_bit(RP, origem);
            set_bit(RP, destino);
            break;
    }

    // verificar xeque

    bool reiEmXeque =
        isupper(p)
        ? EmXeque(true)
        : EmXeque(false);

    // restaurar estado

    PB = PB_old;
    CB = CB_old;
    BB = BB_old;
    TB = TB_old;
    DB = DB_old;
    RB = RB_old;

    PP = PP_old;
    CP = CP_old;
    BP = BP_old;
    TP = TP_old;
    DP = DP_old;
    RP = RP_old;

    return reiEmXeque;
}

bool MovimentoRoque(int origem, int destino)
{
  //Roque branco
  if(origem == coordenada((char*)"e1"))
  {
    if(EmXeque(true))
        return false;
  }
    // Roque curto branco
  if(CasaAtacada(coordenada((char*)"f1"), false))
    return false;

  if(CasaAtacada(coordenada((char*)"g1"), false))
    return false;

    if(origem == coordenada((char*)"e1") &&
       destino == coordenada((char*)"g1"))
    {
        if(reiBrancoMoveu || torreH1Moveu)
            return false;

        if(pieceAt(coordenada((char*)"f1")) != '.')
            return false;

        if(pieceAt(coordenada((char*)"g1")) != '.')
            return false;

        return true;
    }

    // Roque longo branco
  if(CasaAtacada(coordenada((char*)"d1"), false))
    return false;

  if(CasaAtacada(coordenada((char*)"c1"), false))
    return false;

    if(origem == coordenada((char*)"e1") &&
       destino == coordenada((char*)"c1"))
    {
        if(reiBrancoMoveu || torreA1Moveu)
            return false;

        if(pieceAt(coordenada((char*)"b1")) != '.')
            return false;

        if(pieceAt(coordenada((char*)"c1")) != '.')
            return false;

        if(pieceAt(coordenada((char*)"d1")) != '.')
            return false;

        return true;
    }

    //Roque preto
  if(origem == coordenada((char*)"e8"))
  {
    if(EmXeque(false))
        return false;
  }

    // Roque curto preto
  if(CasaAtacada(coordenada((char*)"f8"), false))
    return false;

  if(CasaAtacada(coordenada((char*)"g8"), false))
    return false;

    if(origem == coordenada((char*)"e8") &&
       destino == coordenada((char*)"g8"))
    {
        if(reiPretoMoveu || torreH8Moveu)
            return false;

        if(pieceAt(coordenada((char*)"f8")) != '.')
            return false;

        if(pieceAt(coordenada((char*)"g8")) != '.')
            return false;

        return true;
    }

    // Roque longo preto
  if(CasaAtacada(coordenada((char*)"d8"), false))
    return false;

  if(CasaAtacada(coordenada((char*)"c8"), false))
    return false;

    if(origem == coordenada((char*)"e8") &&
       destino == coordenada((char*)"c8"))
    {
        if(reiPretoMoveu || torreA8Moveu)
            return false;

        if(pieceAt(coordenada((char*)"b8")) != '.')
            return false;

        if(pieceAt(coordenada((char*)"c8")) != '.')
            return false;

        if(pieceAt(coordenada((char*)"d8")) != '.')
            return false;

        return true;
    }

    return false;
}

bool MovimentoRei(int origem, int destino)
{
    int co = coluna(origem);
    int cd = coluna(destino);

    int fo = fileira(origem);
    int fd = fileira(destino);

    int dc = abs(cd - co);
    int df = abs(fd - fo);

    // Rei anda exatamente uma casa
    if(dc <= 1 && df <= 1)
    {
    bool casaAtacada =
    isupper(pieceAt(origem))
    ? CasaAtacada(destino, false)
    : CasaAtacada(destino, true);

    if(casaAtacada)
        return false;

      return true;
    }

    if(MovimentoRoque(origem, destino))
        return true;

      return false;
}

bool MovimentoPeao(int origem, int destino)
{
    int co = coluna(origem);
    int cd = coluna(destino);

    int fo = fileira(origem);
    int fd = fileira(destino);

    char p = pieceAt(origem);

    // Peão branco
    if(p == 'P')
    {
        // Avanço de 1 casa
        if(cd == co &&
           fd == fo + 1 &&
           pieceAt(destino) == '.')
            return true;

        // Avanço de 2 casas da posição inicial
        if(cd == co &&
           fo == 1 &&
           fd == 3 &&
           pieceAt(destino) == '.' &&
           pieceAt(origem + 8) == '.')
            return true;

        // Captura
        if(abs(cd - co) == 1 &&
           fd == fo + 1 &&
           pieceAt(destino) != '.' &&
           strchr("pnbrqk", pieceAt(destino)))
            return true;

        // en passant branco
        if(abs(cd - co) == 1 &&
           fd == fo + 1 &&
           destino == enPassant)
           return true;
          
    }

    // Peão preto
    if(p == 'p')
    {
        // Avanço de 1 casa
        if(cd == co &&
           fd == fo - 1 &&
           pieceAt(destino) == '.')
            return true;

        // Avanço de 2 casas da posição inicial
        if(cd == co &&
           fo == 6 &&
           fd == 4 &&
           pieceAt(destino) == '.' &&
           pieceAt(origem - 8) == '.')
            return true;

        // Captura
        if(abs(cd - co) == 1 &&
           fd == fo - 1 &&
           pieceAt(destino) != '.' &&
           strchr("PNBRQK", pieceAt(destino)))
            return true;

        // en passant preto
        if(abs(cd - co) == 1 &&
           fd == fo - 1 &&
           destino == enPassant)
           return true;
    }

    return false;
}

bool MovimentoBispo(int origem, int destino) {
  int co = coluna(origem);
  int cd = coluna(destino);

  int fo = fileira(origem);
  int fd = fileira(destino);

  if (abs(cd - co) != abs(fd - fo))
    return false;

  int passoColuna = (cd > co) ? 1 : -1;
  int passoFileira = (fd > fo) ? 1 : -1;

  int c = co + passoColuna;
  int f = fo + passoFileira;

  while (c != cd && f != fd) {
    int casa = f * 8 + c;

    if (get_bit(ocupadas(), casa))
      return false;

    c += passoColuna;
    f += passoFileira;
  }

  return true;
}

bool MovimentoCavalo(int origem, int destino)
{
    int co = coluna(origem);
    int cd = coluna(destino);

    int fo = fileira(origem);
    int fd = fileira(destino);

    int dc = abs(cd - co);
    int df = abs(fd - fo);

    return (dc == 2 && df == 1) ||
           (dc == 1 && df == 2);
}

bool MovimentoTorre(int origem, int destino){
    int co = coluna(origem);
    int cd = coluna(destino);

    int fo = fileira(origem);
    int fd = fileira(destino);

    // Deve estar na mesma coluna OU na mesma fileira
    if(co != cd && fo != fd)
        return false;

    // Movimento vertical
    if(co == cd)
    {
        int passo = (fd > fo) ? 1 : -1;

        for(int f = fo + passo; f != fd; f += passo)
        {
            int casa = f * 8 + co;

            if(get_bit(ocupadas(), casa))
                return false;
        }
    }

    // Movimento horizontal
    else
    {
        int passo = (cd > co) ? 1 : -1;

        for(int c = co + passo; c != cd; c += passo)
        {
            int casa = fo * 8 + c;

            if(get_bit(ocupadas(), casa))
                return false;
        }
    }
    return true;
}

bool MovimentoDama(int origem, int destino)
{
    return MovimentoBispo(origem, destino)
        || MovimentoTorre(origem, destino);
}

bool capturas(int origem, int destino) {

  String PecasB = "PNBRQK";
  String pecasp = "pnbrqk";
  char p1 = pieceAt(origem);
  char p2 = pieceAt(destino);

  // Verifica se p2 contém esse caractere
  if (pecasp.indexOf(p2) != -1) {  // indexOf retorna -1 se não encontrar, se ele enccontrar retorna a posição da string procurada na string observada.
    if (pecasp.indexOf(p1) != -1) {
                enviarMensagem("Lance ilegal,");
                enviarMensagem("Faça outro lance");
      return false;
    } else {
      switch (p2) {
        case 'p':
          clear_bit(PP, destino);
          break;

        case 'n':
          clear_bit(CP, destino);
          break;
        case 'b':
          clear_bit(BP, destino);
          break;
        case 'r':
          clear_bit(TP, destino);
          break;
        case 'q':
          clear_bit(DP, destino);
          break;
        case 'k':
          clear_bit(RP, destino);
          break;
      }
      return true;
    }
  }

  if (PecasB.indexOf(p2) != -1) {  // indexOf retorna -1 se não encontrar, ou seja, a peça na casa de destino é preta
    if (PecasB.indexOf(p1) != -1) {
                enviarMensagem("Lance ilegal,");
                enviarMensagem("Faça outro lance");
      return false;
    } else {
      switch (p2) {
        case 'P':
          clear_bit(PB, destino);
          break;

        case 'N':
          clear_bit(CB, destino);
          break;
        case 'B':
          clear_bit(BB, destino);
          break;
        case 'R':
          clear_bit(TB, destino);
          break;
        case 'Q':
          clear_bit(DB, destino);
          break;
        case 'K':
          clear_bit(RB, destino);
          break;
      }
      return true;
    }
  }
  return true;
}

bool Verificacao(int origem, int destino) {
  switch (pieceAt(origem)) {
    case 'P':
    case 'p':

    if(!MovimentoPeao(origem, destino)){
                enviarMensagem("Lance ilegal,");
                enviarMensagem("Faça outro lance");
        return false;
    }
    break;

    case 'K':
    case 'k':

      if (!MovimentoRei(origem, destino)) {
                enviarMensagem("Lance ilegal,");
                enviarMensagem("Faça outro lance");
        return false;
      }
      break;

    case 'B':
    case 'b':

      if (!MovimentoBispo(origem, destino)) {
              enviarMensagem("Lance ilegal,");
              enviarMensagem("Faça outro lance");
        return false;
      }
      break;

    case 'N':
    case 'n':

      if(!MovimentoCavalo(origem, destino)){
                enviarMensagem("Lance ilegal,");
                enviarMensagem("Faça outro lance");
        return false;
      }
    break;

    case 'R':
    case 'r':

        if(!MovimentoTorre(origem, destino)){
                enviarMensagem("Lance ilegal,");
                enviarMensagem("Faça outro lance");
            return false;
        }
        break;

    case 'Q':
    case 'q':

        if(!MovimentoDama(origem, destino)){
                enviarMensagem("Lance ilegal,");
                enviarMensagem("Faça outro lance");
            return false;
        }
        break;

      return true;
  }
  return true;
}

bool ExisteLanceLegal(bool brancas)
{
    for(int origem = 0; origem < 64; origem++)
    {
        char p = pieceAt(origem);

        if(p == '.')
            continue;

        // Ignora peças da cor errada
        if(brancas && !isupper(p))
            continue;

        if(!brancas && !islower(p))
            continue;

        for(int destino = 0; destino < 64; destino++)
        {
            if(origem == destino)
                continue;

            // Não pode capturar peça própria
            char alvo = pieceAt(destino);

            if(alvo != '.')
            {
                if(brancas &&
                   isupper(alvo))
                    continue;

                if(!brancas &&
                   islower(alvo))
                    continue;
            }

            bool movimentoValido = false;

            switch(p)
            {
                case 'P':
                case 'p':
                    movimentoValido =
                        MovimentoPeao(origem, destino);
                    break;

                case 'N':
                case 'n':
                    movimentoValido =
                        MovimentoCavalo(origem, destino);
                    break;

                case 'B':
                case 'b':
                    movimentoValido =
                        MovimentoBispo(origem, destino);
                    break;

                case 'R':
                case 'r':
                    movimentoValido =
                        MovimentoTorre(origem, destino);
                    break;

                case 'Q':
                case 'q':
                    movimentoValido =
                        MovimentoDama(origem, destino);
                    break;

                case 'K':
                case 'k':
                    movimentoValido =
                        MovimentoRei(origem, destino);
                    break;
            }

            if(!movimentoValido)
                continue;

            if(MovimentoDeixaReiEmXeque(origem, destino))
                continue;

            // Encontrou um lance legal
            return true;
        }
    }

    return false;
}

bool JogadorCorreta(int origem)
{
    char p = pieceAt(origem);

    if(p == '.')
        return false;

    if(vezDasBrancas && isupper(p))
        return true;

    if(!vezDasBrancas && islower(p))
        return true;

    return false;
}


void movimento(char ini[3], char fim[3], char promocao) {
  int origem = coordenada(ini);
  int destino = coordenada(fim);

  if(!JogadorCorreta(origem))
  {
    if(vezDasBrancas)
        enviarMensagem("Jogue Novamente");

    else
        enviarMensagem("Jogue Novamente");

    return;
  }

  if (!Verificacao(origem, destino)) {
    return;
  }

  if(pieceAt(origem) == '.'){
    enviarMensagem("Lance Impossível");
    return;
  }

  if(MovimentoDeixaReiEmXeque(origem, destino))
  {
    enviarMensagem("Seu rei ficaria em xeque");
    return;
  }

  if (pieceAt(origem) != pieceAt(destino)) {

    if (pieceAt(destino) != '.') {
      if (!capturas(origem, destino))
        return;
    }

    bool ehEnPassant = false;

    char p = pieceAt(origem);

    if((p == 'P' || p == 'p') &&
      destino == enPassant &&
      pieceAt(destino) == '.')
    {
      ehEnPassant = true;
    }

    if(ehEnPassant)
{
    if(p == 'P')
    {
        clear_bit(PP, destino - 8);
    }
    else if(p == 'p')
    {
        clear_bit(PB, destino + 8);
    }
}

    switch (pieceAt(origem)) {
      case 'P':

        if(destino - origem == 16)
          enPassant = origem + 8;

        clear_bit(PB, origem);
        set_bit(PB, destino);

        if(fileira(destino) == 7){
          PromocaoPeao(destino, true, toupper(promocao));
        }
        break;

      case 'N':
        clear_bit(CB, origem);
        set_bit(CB, destino);
        break;

      case 'B':
        clear_bit(BB, origem);
        set_bit(BB, destino);
        break;

      case 'R':
        if(origem == coordenada((char*)"a1"))
        torreA1Moveu = true;

        if(origem == coordenada((char*)"h1"))
        torreH1Moveu = true;

        clear_bit(TB, origem);
        set_bit(TB, destino);
        break;

      case 'Q':
        clear_bit(DB, origem);
        set_bit(DB, destino);
        break;

      case 'K':
        if(origem == coordenada((char*)"e1") &&
        destino == coordenada((char*)"g1"))
        {
        clear_bit(TB, coordenada((char*)"h1"));
        set_bit(TB, coordenada((char*)"f1"));
        }

        if(origem == coordenada((char*)"e1") &&
        destino == coordenada((char*)"c1"))
        {
        clear_bit(TB, coordenada((char*)"a1"));
        set_bit(TB, coordenada((char*)"d1"));
        }

        reiBrancoMoveu = true;

        clear_bit(RB, origem);
        set_bit(RB, destino);
        break;

      case 'p':

        if(origem - destino == 16)
          enPassant = origem - 8;

        clear_bit(PP, origem);
        set_bit(PP, destino);

        if(fileira(destino) == 0){
          PromocaoPeao(destino, false, tolower(promocao));
        }
        break;

      case 'n':
        clear_bit(CP, origem);
        set_bit(CP, destino);
        break;

      case 'b':
        clear_bit(BP, origem);
        set_bit(BP, destino);
        break;

      case 'r':
        if(origem == coordenada((char*)"a8"))
        torreA8Moveu = true;

        if(origem == coordenada((char*)"h8"))
        torreH8Moveu = true;

        clear_bit(TP, origem);
        set_bit(TP, destino);
        break;

      case 'q':
        clear_bit(DP, origem);
        set_bit(DP, destino);
        break;

      case 'k':
        if(origem == coordenada((char*)"e8") &&
        destino == coordenada((char*)"g8"))
        {
        clear_bit(TP, coordenada((char*)"h8"));
        set_bit(TP, coordenada((char*)"f8"));
        }

        if(origem == coordenada((char*)"e8") &&
        destino == coordenada((char*)"c8"))
        {
        clear_bit(TP, coordenada((char*)"a8"));
        set_bit(TP, coordenada((char*)"d8"));
        }

        reiPretoMoveu = true;

        clear_bit(RP, origem);
        set_bit(RP, destino);
        break;
    }
    if(EmXeque(true))
    {
    enviarMensagem("Rei branco em xeque");
    }

    if(EmXeque(false))
    {
    enviarMensagem("Rei preto em xeque");
    }

    vezDasBrancas = !vezDasBrancas;

  } else {
    enviarMensagem("Lance ilegal,");
    enviarMensagem("Faça outro lance");
    
    return;
  }
  //Mate das pretas
  if(EmXeque(true) && !ExisteLanceLegal(true))
  {
    enviarMensagem("Xeque-mate! Pretas vencem.");
    partidaEncerrada = true;
  }
  //Mate das pretas
  if(EmXeque(false) && !ExisteLanceLegal(false))
  {
    enviarMensagem("Xeque-mate! Brancas vencem.");
    partidaEncerrada = true;
  }
  //Rei preto afogado
  if(!EmXeque(true) && !ExisteLanceLegal(true))
  {
    enviarMensagem("Afogamento. Empate.");
    partidaEncerrada = true;
  }
  //Rei branco afogado
  if(!EmXeque(false) && !ExisteLanceLegal(false))
  {
    enviarMensagem("Afogamento. Empate.");
    partidaEncerrada = true;
  }
}


void processarEntrada(Stream& entrada, const char* origem) {

  if (entrada.available() > 0) {

    String texto = entrada.readStringUntil('\n');
    texto.trim();

    Serial.print("Recebido via ");
    Serial.print(origem);
    Serial.print(": ");
    Serial.println(texto);

    // Converte a frase recebida para UCI
    String jogada = converterJogada(texto);

    Serial.print("Jogada traduzida: ");
    enviarMensagem(jogada);

    // Verifica se a jogada possui o formato correto
    if (!jogadaValida(jogada)) {
      Serial.println("JOGADA INVALIDA");
      Serial.println("----------------------");
      return;
    }

    Serial.println("JOGADA VALIDA");

    // Impede jogadas depois do encerramento da partida
    if (partidaEncerrada) {
      Serial.println("A partida terminou. Digite novo para reiniciar.");
      enviarMensagem("A partida terminou. Fale para reiniciar.");
      return;
    }

    // Separa a casa inicial e a casa de destino
    char inicial[3];
    char destino[3];
    char promocao = '\0';

    inicial[0] = jogada[0];
    inicial[1] = jogada[1];
    inicial[2] = '\0';

    destino[0] = jogada[2];
    destino[1] = jogada[3];
    destino[2] = '\0';

    // Identifica promoção, caso exista
    if (jogada.length() >= 5) {
      promocao = jogada[4];
    }

    // Executa a jogada no jogo de xadrez
    movimento(inicial, destino, promocao);

    // Atualiza a representação do tabuleiro
    printposicao();

    Serial.println("----------------------");
  }
}


void printposicao()  //Função que mostra a posição no terminal
{
  Serial.println("Posição atual");

  for (int rank = 0; rank < 8; rank++) {
    Serial.print(8 - rank);
    Serial.print(" ");

    for (int file = 0; file < 8; file++) {
      int sq = (7 - rank) * 8 + file;

      Serial.print(pieceAt(sq));
      Serial.print(" ");
    }

    Serial.println();
  }



  Serial.println("  a b c d e f g h");

  if(vezDasBrancas){
    enviarMensagem("Vez das brancas");
  }
  else{
    enviarMensagem("Vez das pretas");
  }
}


void setup() {

  // Inicializa o Monitor Serial
  Serial.begin(9600);

  // Inicializa o Bluetooth
  SerialBT.begin("ESP32BT");

  Serial.println("Bluetooth ativado!");
  Serial.println("Conecte-se ao ESP32.");
  Serial.println("Envie uma jogada pelo Bluetooth.");

  // Mostra a posição inicial
  printposicao();
}


void loop() {
  String lance;

  processarEntrada(SerialBT, "Bluetooth");

  if(partidaEncerrada)
  {
    Serial.println("Partida encerrada. Digite 'novo' para iniciar outra partida.");

    if(Serial.available())
    {
        String comando = Serial.readStringUntil('\n');
        comando.trim();

        if(comando == "novo")
        {
            ReiniciarPartida();
        }
    }

    return;
  }

  if (Serial.available()) {

    char inicial[3];
    char destino[3];
    char promocao = '\0';
    Serial.println("Faça seu lance");
    enviarMensagem("Faça seu lance");
    lance = Serial.readStringUntil('\n');
    lance.trim();

    if(lance == "novo")
    {
    ReiniciarPartida();
    return;
    }

    inicial[0] = lance[0];
    inicial[1] = lance[1];
    inicial[2] = '\0';

    destino[0] = lance[2];
    destino[1] = lance[3];
    destino[2] = '\0';

    if(lance.length() >= 5){
      promocao = lance[4];
    }

    movimento(inicial, destino, promocao);

    printposicao();
  }
}