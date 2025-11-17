# Interface Android para Angband

## Visão Geral

Esta é uma interface nativa para Android do Angband, projetada especificamente para dispositivos touch, evitando o uso do teclado completo. A interface fornece controles virtuais otimizados para telas sensíveis ao toque.

## Características Principais

### Controles Touch-Friendly

A interface Android foi projetada para minimizar a necessidade de teclado, oferecendo:

1. **D-Pad Virtual (Esquerda Inferior)**
   - 8 direções de movimento + centro
   - Navegação intuitiva pelo calabouço
   - Layout em grade 3x3

2. **Botões de Ação (Direita Inferior)**
   - **Get (A)**: Pegar itens
   - **Drop (B)**: Soltar itens
   - **Look (X)**: Examinar
   - **Inv (Y)**: Inventário

3. **Barra Superior**
   - **Map**: Visão geral do mapa
   - **Char**: Tela do personagem
   - **Magic**: Lançar magias/usar habilidades
   - **Menu**: Menu do jogo

4. **Toque Direto no Mapa**
   - Toque em qualquer ponto do mapa para interagir
   - Conversão automática para coordenadas do jogo

### Gestos Suportados

- **Toque Simples**: Interação básica
- **Toque Duplo**: Examinar detalhes
- **Pressão Longa**: Menu contextual
- **Deslizar**: Rolagem (em menus)

## Estrutura de Arquivos

```
src/android/
├── android-controls.h          # Sistema de controles touch (interface)
├── android-controls.c          # Implementação dos controles
├── java/org/angband/
│   ├── AngbandActivity.java   # Activity principal
│   └── AngbandView.java       # View de renderização
├── AndroidManifest.xml         # Manifesto Android
├── build.gradle                # Configuração do build
├── CMakeLists-android.txt      # Configuração CMake Android
└── README-ANDROID-PT.md        # Esta documentação

src/
└── main-android.c              # Frontend Android principal
```

## Construindo o Projeto

### Requisitos

- Android Studio 2021.1 ou superior
- Android NDK r23 ou superior
- Android SDK API 24 (Android 7.0) ou superior
- CMake 3.22.1 ou superior
- Gradle 8.0 ou superior

### Passos para Build

1. **Preparar o Ambiente**
   ```bash
   # Instalar Android Studio e NDK
   # Configurar as variáveis de ambiente:
   export ANDROID_SDK_ROOT=/path/to/android/sdk
   export ANDROID_NDK_ROOT=/path/to/android/ndk
   ```

2. **Abrir o Projeto**
   ```bash
   cd /path/to/angband/src/android
   # Abrir este diretório no Android Studio
   ```

3. **Build via Android Studio**
   - File → Open → Selecione `src/android`
   - Build → Make Project
   - Run → Run 'app'

4. **Build via Linha de Comando**
   ```bash
   cd src/android
   ./gradlew assembleDebug

   # APK gerado em:
   # build/outputs/apk/debug/angband-debug.apk
   ```

### Build com CMake Standalone

```bash
mkdir build-android
cd build-android

cmake -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake \
      -DANDROID_ABI=arm64-v8a \
      -DANDROID_PLATFORM=android-24 \
      -DSUPPORT_ANDROID_FRONTEND=ON \
      ..

make
```

## Instalação

### Via Android Studio
1. Conecte seu dispositivo Android ou inicie um emulador
2. Clique em "Run" no Android Studio
3. Selecione o dispositivo alvo

### Via Linha de Comando
```bash
# Instalar APK
adb install build/outputs/apk/debug/angband-debug.apk

# Verificar instalação
adb shell pm list packages | grep angband
```

## Uso da Interface

### Controles Básicos

#### Movimento
- Use o D-Pad virtual no canto inferior esquerdo
- Ou toque diretamente no mapa para mover para lá

#### Ações Comuns
- **Pegar Item**: Botão "Get" (A) ou tecla ','
- **Soltar Item**: Botão "Drop" (B)
- **Examinar**: Botão "Look" (X)
- **Inventário**: Botão "Inv" (Y)

#### Ações Especiais
- **Descansar**: Botão "Rest" (barra superior)
- **Procurar**: Botão "Search"
- **Mapa**: Botão "Map" - visão geral
- **Magias**: Botão "Magic"

### Menu Contextual

Pressione e segure em qualquer lugar da tela para abrir o menu contextual com ações adicionais:
- Equipar/Desequipar
- Usar item
- Destruir item
- Outras ações contextuais

### Layouts de Controle

A interface adapta automaticamente os controles baseado no contexto:

1. **LAYOUT_NORMAL**: Modo de jogo padrão
   - Todos os controles visíveis

2. **LAYOUT_TARGETING**: Modo de mira
   - Apenas controles direcionais e confirmação

3. **LAYOUT_INVENTORY**: Telas de inventário/equipamento
   - Controles otimizados para navegação de listas

4. **LAYOUT_TEXT**: Entrada de texto mínima
   - Apenas controles essenciais

## Configuração

### Ajustes Disponíveis

Os seguintes aspectos podem ser configurados em `android-controls.h`:

```c
// Tamanho dos botões (porcentagem da altura da tela)
#define DPAD_SIZE_RATIO 0.25f      // D-Pad: 25% da altura
#define ACTION_SIZE_RATIO 0.16f     // Botões: 16% da altura

// Transparência dos controles (0.0 = invisível, 1.0 = opaco)
#define CONTROL_ALPHA 0.7f

// Feedback háptico
#define VIBRATE_ON_PRESS true
#define VIBRATE_DURATION 20         // milissegundos
```

### Personalizando Mapeamento de Teclas

Edite `control_mappings` em `android-controls.c`:

```c
static const struct {
    android_ctrl_button button;
    uint32_t keycode;
    uint8_t mods;
    const char *label;
} control_mappings[] = {
    { CTRL_ACTION_A, 'g', 0, "Get" },
    // Adicione ou modifique mapeamentos aqui
};
```

## Arquitetura Técnica

### Componentes Nativos (C)

1. **main-android.c**
   - Frontend principal do Angband
   - Implementa hooks do terminal (`Term_*`)
   - Gerencia fila de eventos
   - Interface JNI com Java

2. **android-controls.c/h**
   - Sistema de controles virtuais
   - Detecção de toque e gestos
   - Layouts adaptativos
   - Menu contextual

### Componentes Java

1. **AngbandActivity.java**
   - Activity principal
   - Gerenciamento do ciclo de vida
   - Interface JNI
   - Extração de assets

2. **AngbandView.java**
   - Renderização do jogo
   - Desenho dos controles
   - Processamento de toques
   - Threads de render e jogo

### Fluxo de Eventos

```
Toque na Tela
    ↓
AngbandView.onTouchEvent()
    ↓
nativeTouchEvent() [JNI]
    ↓
android_controls_process_touch()
    ↓
queue_event() [Thread-safe]
    ↓
CheckEvents()
    ↓
Term_keypress() ou Term_mousepress()
    ↓
Motor do Jogo
```

### Threading

- **UI Thread**: Renderização da interface
- **Render Thread**: ~30 FPS, desenha tela e controles
- **Game Thread**: Loop principal do jogo
- **Event Queue**: Comunicação thread-safe

## Resolução de Problemas

### Jogo não inicia
1. Verifique os logs do Android:
   ```bash
   adb logcat | grep Angband
   ```
2. Confirme que os arquivos de dados foram extraídos corretamente
3. Verifique permissões de armazenamento

### Controles não respondem
1. Verifique se `android_controls_init()` foi chamado
2. Confirme dimensões da tela no log
3. Teste com toque direto no mapa

### Crash ao iniciar
1. Verifique compatibilidade da ABI (arm64-v8a, armeabi-v7a)
2. Confirme NDK versão r23+
3. Verifique logs nativos:
   ```bash
   adb logcat | grep "native crash"
   ```

### Performance ruim
1. Reduza a frequência de renderização
2. Desabilite transparência dos controles
3. Use build Release em vez de Debug

## Desenvolvimento Futuro

### Melhorias Planejadas

- [ ] Suporte a temas de cores customizáveis
- [ ] Gestos adicionais (pinch-to-zoom)
- [ ] Perfis de controle salvos
- [ ] Teclado virtual para nomes
- [ ] Suporte a gamepad Bluetooth
- [ ] Multiplayer local via WiFi
- [ ] Integração com Google Play Games

### Como Contribuir

1. Fork o repositório
2. Crie uma branch para sua feature
3. Commit suas mudanças
4. Push para a branch
5. Crie um Pull Request

## Suporte

Para reportar bugs ou solicitar features:
- GitHub Issues: https://github.com/angband/angband/issues
- Fórum Angband: https://angband.live

## Licença

Este código está licenciado sob os mesmos termos do Angband principal:
- GNU General Public License v2
- Angband License

## Créditos

- Interface Android baseada no port NDS por Nick McConnell
- Arquitetura terminal do Angband por Ben Harrison
- Controles touch por Angband Android Team

## Changelog

### Versão 1.0.0 (2025-01-XX)
- Implementação inicial da interface Android
- D-Pad virtual 8-direções
- Botões de ação contextuais
- Toque direto no mapa
- Menu contextual com pressão longa
- Layouts adaptativos
- Suporte a hardware keyboard
