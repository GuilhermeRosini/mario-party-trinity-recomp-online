// The menus in Brazilian Portuguese (src/language.h): each text as the menus write it, and what is shown for it.
//
// The English must be the menu's own, letter for letter; tools/check_language.py says which no menu has any more. `{}` is
// a part that changes, `{1}` where the first of them goes and `{1!}` where it goes translated. Names stay as they are in
// the games, which are in English: characters, boards, minigames, modes and items. An option's value is shown in
// capitals, which the toolkit makes only of letters without an accent: those that have one are written in capitals here.
#pragma once

#include <string_view>
#include <utility>

namespace portuguese {
    inline constexpr std::pair<std::string_view, std::string_view> texts[] = {
        // ---- the launcher (src/launcher.cpp) ----
        { "Single Player", "Um jogador" },
        { "Multiplayer Online", "Multiplayer online" },
        { "Local Multiplayer", "Multiplayer local" },
        { "Load the three ROMs first.", "Carregue as três ROMs primeiro." },
        { "Who plays here?", "Quem joga aqui?" },
        { "Each person on this PC presses a key, or a button on their controller. The first to press is player 1.",
          "Cada pessoa neste PC aperta uma tecla, ou um botão do seu controle. Quem apertar primeiro é o jogador 1." },
        { "The keyboard is for one person. Everyone else needs a controller.",
          "O teclado é para uma pessoa só. Cada uma das outras precisa de um controle." },
        { "Press a key or a button", "Aperte uma tecla ou um botão" },
        { "Ready!", "Pronto!" },
        { "Play", "Jogar" },
        { "Done", "Continuar" },
        { "Start over", "Recomeçar" },
        { "Load ROMs", "Carregar ROMs" },
        { "Controls", "Controles" },
        { "Settings", "Configurações" },
        { "Mods", "Mods" },
        { "Exit", "Sair" },
        { "Version {}", "Versão {1}" },
        { "Version {} (this one)", "Versão {1} (a sua)" },
        { "{}: found", "{1}: encontrada" },
        { "{}: missing", "{1}: faltando" },
        { "Load the US ROM of each game (.z64, .v64 or .n64).",
          "Carregue a ROM americana (US) de cada jogo (.z64, .v64 ou .n64)." },
        { "Load the three ROMs first: online play uses all of them.",
          "Carregue as três ROMs primeiro: o modo online usa todas elas." },
        { "Still needed: {}.", "Ainda falta: {1}." },
        { "Still needed: {} and {}.", "Ainda faltam: {1} e {2}." },
        { "Still needed: {} and {} and {}.", "Ainda faltam: {1}, {2} e {3}." },
        { "{} could not be read.", "Não foi possível ler {1}." },
        { "{} is not an N64 ROM.", "{1} não é uma ROM de N64." },
        { "{} is {}, but not the US version.", "{1} é {2}, mas não a versão americana (US)." },
        { "{} is not Mario Party, Mario Party 2 or Mario Party 3.",
          "{1} não é Mario Party, Mario Party 2 nem Mario Party 3." },
        { "{}'s ROM could not be saved in {}.", "Não foi possível salvar a ROM de {1} em {2}." },
        { "Language: English", "Idioma: Português (Brasil)" },
        { "Select Game Mode", "Escolha o modo de jogo" },
        { "Go back", "Voltar" },

        // ---- what is asked and said over a menu ----
        { "Are you sure you want to quit?", "Quer mesmo sair?" },
        { "Any progress since your last save will be lost.", "O que você fez desde o último salvamento será perdido." },
        { "Quit", "Sair" },
        { "Cancel", "Cancelar" },
        { "OK", "OK" },
        { "Close", "Fechar" },
        { "Back", "Voltar" },
        { "Apply", "Aplicar" },
        // under a page, before the button that does it
        { "{}:", "{1!}:" },
        { "Previous Tab", "Aba anterior" },
        { "Next Tab", "Próxima aba" },
        { "Discard", "Descartar" },
        { "{} options have unapplied changes.", "Há mudanças não aplicadas em {1!}." },
        { "Would you like to apply or discard the changes?", "Quer aplicar ou descartar as mudanças?" },
        { "Failed to open ROM file.", "Não foi possível abrir o arquivo da ROM." },
        { "This is not a valid ROM file.", "Este arquivo não é uma ROM válida." },
        { "An unknown error has occurred.", "Ocorreu um erro desconhecido." },

        // ---- the settings' tabs and shared words ----
        { "General", "Geral" },
        { "Graphics", "Gráficos" },
        { "Sound", "Som" },
        { "On", "Ligado" },
        { "Off", "Desligado" },
        { "Fast", "RÁPIDO" },
        { "Skip", "Pular" },
        { "High Detail", "Mais detalhes" },
        { "Hide During Animation", "OCULTAR NA ANIMAÇÃO" },
        { "Hold", "Segurar" },
        { "Toggle", "Alternar" },
        { "Reduced", "Reduzido" },
        { "Full Color", "Todas as cores" },
        { "Smooth", "Suave" },
        { "Show Only", "SÓ MOSTRAR" },
        { "Keyboard", "Teclado" },
        { "Controller", "Controle" },
        { "Zoom to Fill", "Preencher a tela" },
        { "Windowed", "Janela" },
        { "Fullscreen", "Tela cheia" },
        { "Expand", "Expandir" },
        { "None", "Nenhum" },
        { "Display", "Monitor" },
        { "Sharp", "NÍTIDO" },
        { "Nearest", "Pixelado" },

        // ---- General ----
        { "Language", "Idioma" },
        { "The language of this program's menus and of what the three games say in their message boxes."
          "<br/>"
          "Names (characters, items, boards, minigames) and what is drawn as a picture stay in English. In an online room, "
          "each player may have their own language.",
          "O idioma dos menus deste programa e das falas e mensagens dos três jogos."
          "<br/>"
          "Nomes (personagens, itens, tabuleiros, minigames) e o que é desenhado como imagem continuam em inglês. Em uma "
          "sala online, cada jogador pode usar o seu idioma." },
        { "Rumble Strength", "Força da vibração" },
        { "Controls the strength of rumble when using a controller that supports it. "
          "<b>Setting this to zero will disable rumble.</b>",
          "A força da vibração, nos controles que vibram. <b>Em zero, a vibração fica desligada.</b>" },
        { "Gyro Sensitivity", "Sensibilidade do giroscópio" },
        { "Controls the sensitivity of gyro aiming when using items in first person for controllers that support it."
          "<b>Setting this to zero will disable gyro.</b>"
          "<br />"
          "<br />"
          "<b>Note: To recalibrate controller gyro, set the controller down on a still, flat surface for 5 seconds.</b>",
          "A sensibilidade da mira pelo giroscópio, nos controles que têm um. "
          "<b>Em zero, o giroscópio fica desligado.</b>"
          "<br />"
          "<br />"
          "<b>Para recalibrar o giroscópio, deixe o controle parado em uma superfície plana por 5 segundos.</b>" },
        { "Mouse Sensitivity", "Sensibilidade do mouse" },
        { "Controls the sensitivity of mouse aiming when using items in first person. <b>Setting this to zero will disable mouse aiming.</b>"
          "<br />"
          "<br />"
          "<b>Note: This option does not allow mouse buttons to activate items. Mouse aiming is intended to be used with inputs that are mapped to mouse movement, such as gyro on Steam Deck.</b>",
          "A sensibilidade da mira pelo mouse. <b>Em zero, a mira pelo mouse fica desligada.</b>"
          "<br />"
          "<br />"
          "<b>Esta opção não faz os botões do mouse usarem itens. Ela serve para o que imita o movimento do mouse, como o "
          "giroscópio do Steam Deck.</b>" },
        { "Joystick Deadzone", "Zona morta do analógico" },
        { "Applies a deadzone to joystick inputs.",
          "Quanto o analógico precisa sair do centro para o jogo perceber." },
        { "Background Input Mode", "Controle em segundo plano" },
        { "Allows the game to read controller input when out of focus."
          "<br/>"
          "<b>This setting does not affect keyboard input.</b>",
          "Se o jogo continua lendo o controle quando outra janela está na frente."
          "<br/>"
          "<b>Não muda nada para o teclado.</b>" },
        { "Board Movement", "Movimento no tabuleiro" },
        { "How fast the players walk from space to space on a board."
          "<br/>"
          "<b>Fast:</b> in half the time, as Mario Party 3's own Fast walking speed does, whatever the walking speed in "
          "a game's pause menu says. "
          "<b>Original:</b> as on the console.",
          "A velocidade com que os jogadores andam de casa em casa no tabuleiro."
          "<br/>"
          "<b>Rápido:</b> na metade do tempo, como a velocidade Fast do Mario Party 3, seja qual for a velocidade "
          "escolhida no menu de pausa do jogo. "
          "<b>Original:</b> como no console." },
        { "Map Scrolling", "Rolagem do mapa" },
        { "How fast the view moves when you look around a board's map."
          "<br/>"
          "<b>Fast:</b> twice as fast. "
          "<b>Original:</b> as on the console.",
          "A velocidade da câmera quando você olha o mapa do tabuleiro."
          "<br/>"
          "<b>Rápido:</b> duas vezes mais rápido. "
          "<b>Original:</b> como no console." },
        { "Character Models", "Modelos dos personagens" },
        { "Which of a character's models the game draws. Each character has a high detail model and less detailed "
          "ones, which many minigames and screens use."
          "<br/>"
          "<b>High Detail:</b> the high detail one everywhere. Takes effect from the next minigame or screen. "
          "<b>Original:</b> the one each scene picks, as on the console.",
          "Qual modelo de cada personagem o jogo desenha. Cada um tem um modelo detalhado e outros mais simples, que "
          "muitos minigames e telas usam."
          "<br/>"
          "<b>Mais detalhes:</b> o modelo detalhado em todo lugar. Vale a partir do próximo minigame ou tela. "
          "<b>Original:</b> o que cada cena escolhe, como no console." },
        { "Message Box Text", "Texto das caixas de mensagem" },
        { "The text of a message box while the box opens and closes.<br/>"
          "<b>Original:</b> drawn squashed with the box as it grows and shrinks, as on the console. "
          "<b>Hide During Animation:</b> shown once the box is fully open, and hidden as it starts to close.",
          "O texto de uma caixa de mensagem enquanto ela abre e fecha.<br/>"
          "<b>Original:</b> aparece espremido junto com a caixa, como no console. "
          "<b>Ocultar na animação:</b> aparece quando a caixa termina de abrir e some quando ela começa a fechar." },
        { "Fast-Forward Speed", "Velocidade do avanço rápido" },
        { "How many times as fast the game plays with the Fast-Forward button, which is on the Controls tab."
          "<br/>"
          "A computer that can't draw the game that fast plays it as fast as it can.",
          "Quantas vezes mais rápido o jogo fica com o botão Avanço rápido, que está na aba Controles."
          "<br/>"
          "Se o computador não conseguir desenhar tão rápido, o jogo vai o mais rápido que ele puder." },
        { "Fast-Forward Button", "Botão de avanço rápido" },
        { "How the Fast-Forward button works."
          "<br/>"
          "<b>Hold:</b> the game is faster for as long as the button is held. "
          "<b>Toggle:</b> one press makes it faster, and the next puts it back.",
          "Como funciona o botão Avanço rápido."
          "<br/>"
          "<b>Segurar:</b> o jogo fica rápido enquanto o botão estiver apertado. "
          "<b>Alternar:</b> um toque acelera o jogo e o seguinte volta ao normal." },
        { "Fast-Forward Volume", "Volume do avanço rápido" },
        { "How loud the game is while it is faster, as a part of the main volume on the Sound tab."
          "<br/>"
          "Its music and sounds keep their normal speed. At 0% it is silent until it is back at the normal speed.",
          "O volume do jogo enquanto está acelerado, em relação ao volume principal da aba Som."
          "<br/>"
          "A música e os sons continuam na velocidade normal. Em 0%, o jogo fica mudo até voltar à velocidade normal." },
        { "Rewind and Save States", "Voltar no tempo e estados salvos" },
        { "Lets you take the game back: hold Rewind to go back through the last minutes, or keep a moment with Save State "
          "and return to it with Load State. The buttons are on the Controls tab."
          "<br/>"
          "It takes effect the next time the game starts. What is kept is gone when the game closes, and online play has "
          "none of it.",
          "Permite voltar o jogo: segure Voltar no tempo para rever os últimos minutos, ou guarde um momento com Salvar "
          "estado e volte a ele com Carregar estado. Os botões estão na aba Controles."
          "<br/>"
          "Vale a partir da próxima vez que o jogo começar. O que foi guardado some quando o jogo fecha, e o modo online "
          "não tem nada disso." },
        { "Party Extras", "Extras da festa" },
        { "What this program adds to the party, in one switch.<br/>"
          "<b>On:</b> more characters to pick for a party, from the game's next start, and the skips "
          "below can be turned on. An online match has the game's own characters, and its host's skips. "
          "<b>Off:</b> the party as on the console.",
          "O que este programa acrescenta à festa, em um só botão.<br/>"
          "<b>Ligado:</b> mais personagens para escolher, a partir da próxima vez que o jogo começar, e as opções de pular "
          "abaixo ficam disponíveis. Uma partida online tem só os personagens do próprio jogo e pula o que o anfitrião "
          "escolheu. "
          "<b>Desligado:</b> a festa como no console." },
        { "Startup Logos", "Logos de abertura" },
        { "What comes before the title screen.<br/>"
          "<b>Original:</b> the logos and the opening movie, as on the console. "
          "<b>Skip:</b> the game starts at the title screen.",
          "O que vem antes da tela de título.<br/>"
          "<b>Original:</b> os logos e o filme de abertura, como no console. "
          "<b>Pular:</b> o jogo começa na tela de título." },
        { "Mode Rules", "Regras dos modos" },
        { "Whether you are asked to hear the rules on the way into a mode.<br/>"
          "<b>Original:</b> you are asked first, and the guide introduces the setup. "
          "<b>Skip:</b> Battle Royal, Duel and the Mini-Game Room start as soon as you pick them, and Random Battle and "
          "Game Guy's Room once you say you want to play. The setup opens with how many will play.",
          "Se o jogo pergunta se você quer ouvir as regras ao entrar em um modo.<br/>"
          "<b>Original:</b> ele pergunta antes, e o guia apresenta a preparação. "
          "<b>Pular:</b> Battle Royal, Duel e Mini-Game Room começam assim que você os escolhe, e Random Battle e Game "
          "Guy's Room depois que você diz que quer jogar. A preparação já abre em quantos vão jogar." },
        { "Check for Updates", "Procurar atualizações" },
        { "Whether the program looks for a newer version of itself on GitHub each time it starts."
          "<br/>"
          "<b>On:</b> it looks, and the launcher says so when there is one. Nothing is downloaded until you choose to "
          "update. "
          "<b>Off:</b> it only looks when you open What's New in the launcher.",
          "Se o programa procura uma versão mais nova no GitHub toda vez que abre."
          "<br/>"
          "<b>Ligado:</b> ele procura, e a tela inicial avisa quando há uma. Nada é baixado até você escolher atualizar. "
          "<b>Desligado:</b> ele só procura quando você abre Novidades na tela inicial." },
        { "Button Icons", "Ícones dos botões" },
        { "The small pictures of buttons in the games' texts and instructions."
          "<br/>"
          "<b>Auto:</b> what you play with, as the Controls tab has it: your keyboard's keys, a PlayStation controller's "
          "buttons, or the Nintendo 64's buttons with any other controller. "
          "<b>Keyboard:</b> always the keys. "
          "<b>PlayStation:</b> always a PlayStation controller's buttons, for one that Steam or another program shows the "
          "game as an Xbox one. "
          "<b>N64:</b> always the Nintendo 64's buttons.",
          "As figuras de botões nos textos e nas instruções dos jogos."
          "<br/>"
          "<b>Auto:</b> as do que você usa para jogar, como está na aba Controles: as teclas do teclado, os botões de um "
          "controle de PlayStation ou, com qualquer outro controle, os botões do Nintendo 64. "
          "<b>Teclado:</b> sempre as teclas. "
          "<b>PlayStation:</b> sempre os botões de um controle de PlayStation, para quando a Steam ou outro programa "
          "mostra o seu ao jogo como se fosse de Xbox. "
          "<b>N64:</b> sempre os botões do Nintendo 64." },

        // ---- Graphics ----
        { "Resolution", "Resolução" },
        { "Sets the output resolution of the game. <recomp-color primary>Original</recomp-color> matches the game's original 240p resolution. <recomp-color primary>Original 2x</recomp-color> will render at 480p. <recomp-color primary>Auto</recomp-color> will scale based on the game window's resolution.",
          "A resolução do jogo. <recomp-color primary>Original</recomp-color> é a do console, 240p. "
          "<recomp-color primary>Original 2x</recomp-color> é 480p. <recomp-color primary>Auto</recomp-color> acompanha a "
          "resolução da janela do jogo." },
        { "Downsampling Quality", "Qualidade da superamostragem" },
        { "Renders at a higher resolution and scales it down to the output resolution for increased quality. Only available in <recomp-color primary>Original</recomp-color> and <recomp-color primary>Original 2x</recomp-color> resolution."
          "<br />"
          "<br />"
          "Note: <recomp-color primary>4x</recomp-color> downsampling quality at <recomp-color primary>Original 2x</recomp-color> resolution may cause performance issues on low end devices, as it will cause the game to render <recomp-color warning>at almost 4k internal resolution</recomp-color>.",
          "Desenha em uma resolução maior e reduz para a resolução escolhida, com mais qualidade. Só está disponível nas "
          "resoluções <recomp-color primary>Original</recomp-color> e <recomp-color primary>Original 2x</recomp-color>."
          "<br />"
          "<br />"
          "Atenção: <recomp-color primary>4x</recomp-color> com a resolução <recomp-color primary>Original "
          "2x</recomp-color> pode deixar o jogo lento em computadores mais fracos, pois ele desenha <recomp-color "
          "warning>quase em 4K</recomp-color>." },
        { "Downsampling is not available at auto resolution",
          "Indisponível na resolução automática" },
        { "Rendered in {} and scaled to {}", "Desenhado em {1} e reduzido para {2}" },
        { "Aspect Ratio", "Proporção da tela" },
        { "Sets the horizontal aspect ratio. <recomp-color primary>Original</recomp-color> uses the game's original 4:3 aspect ratio. <recomp-color primary>Expand</recomp-color> will adjust to match the game window's aspect ratio.",
          "A proporção da imagem. <recomp-color primary>Original</recomp-color> usa o 4:3 do console. <recomp-color "
          "primary>Expandir</recomp-color> acompanha a proporção da janela do jogo." },
        { "Window Mode", "Modo de janela" },
        { "Sets whether the game should display <recomp-color primary>Windowed</recomp-color> or <recomp-color primary>Fullscreen</recomp-color>. You can also use <recomp-color primary>F11</recomp-color> or <recomp-color primary>Alt + Enter</recomp-color> to toggle this option.",
          "Se o jogo aparece em <recomp-color primary>Janela</recomp-color> ou em <recomp-color primary>Tela "
          "cheia</recomp-color>. Você também pode trocar com <recomp-color primary>F11</recomp-color> ou <recomp-color "
          "primary>Alt + Enter</recomp-color>." },
        { "Framerate", "Quadros por segundo" },
        { "Sets the game's output framerate. This option does not affect gameplay."
          "<br />"
          "<br />"
          "Note: If you have issues with <recomp-color primary>Display</recomp-color> mode while using an external frame limiter, use <recomp-color primary>Manual</recomp-color> mode instead and configure it to that same frame limit."
          "<br />"
          "<br />"
          "<recomp-color primary>Detected display refresh rate: {}hz</recomp-color>",
          "Quantos quadros por segundo o jogo mostra. Não muda nada no modo de jogar."
          "<br />"
          "<br />"
          "Se o modo <recomp-color primary>Monitor</recomp-color> der problema com um limitador de quadros externo, use "
          "<recomp-color primary>Manual</recomp-color> e coloque o mesmo limite."
          "<br />"
          "<br />"
          "<recomp-color primary>Taxa de atualização do seu monitor: {1} Hz</recomp-color>" },
        { "MS Anti-Aliasing", "Suavização de bordas (MSAA)" },
        { "Sets the multisample anti-aliasing (MSAA) quality level. This reduces jagged edges in the final image at the expense of rendering performance."
          "<br />"
          "<br />"
          "<recomp-color primary>Note: This option won't be available if your GPU does not support programmable MSAA sample positions, as it is currently required to avoid rendering glitches.</recomp-color>",
          "O nível da suavização de bordas (MSAA). Diminui o serrilhado da imagem, mas exige mais do computador."
          "<br />"
          "<br />"
          "<recomp-color primary>Esta opção não aparece se a sua placa de vídeo não tiver posições de amostra MSAA "
          "programáveis, necessárias para evitar falhas na imagem.</recomp-color>" },
        { "Available", "Disponível" },
        { "Not available (missing sample positions support)",
          "Não disponível (a placa de vídeo não tem posições de amostra)" },
        { "Texture LOD", "Detalhe das texturas ao longe" },
        { "Sets how far away textures switch to their smaller, softer mip-map levels. <recomp-color primary>Sharp</recomp-color> switches them by the output resolution, so distant textures stay sharp at high resolutions. <recomp-color primary>Original</recomp-color> switches them where the N64 did at 240p, so distant ground softens into the game's fog as it was made to.",
          "A que distância as texturas passam para versões menores e mais borradas. <recomp-color "
          "primary>Nítido</recomp-color> segue a resolução da imagem, e o que está longe continua nítido. <recomp-color "
          "primary>Original</recomp-color> troca onde o N64 trocava, em 240p, e o chão distante se mistura à névoa do "
          "jogo." },
        { "Texture Filtering", "Filtro das texturas" },
        { "Sets how textures are smoothed when drawn. Games mix two kinds: most sprites and backgrounds are sharp, while some, and most 3D models, are smoothed. <recomp-color primary>Original</recomp-color> draws each as the game does, sharp or smoothed. <recomp-color primary>Nearest</recomp-color> draws every texture sharp, its pixels kept square, 3D models' too.",
          "Como as texturas são suavizadas. Os jogos misturam dois tipos: a maioria das figuras e dos fundos é nítida, e "
          "alguns deles e quase todos os modelos 3D são suavizados. <recomp-color primary>Original</recomp-color> desenha "
          "cada uma como o jogo faz. <recomp-color primary>Pixelado</recomp-color> desenha todas nítidas, com os pixels "
          "quadrados, até nos modelos 3D." },
        { "HUD Placement", "Posição do placar" },
        { "Adjusts the placement of HUD elements to fit the selected aspect ratio. <recomp-color primary>Expand</recomp-color> will use the aspect ratio of the game's output window.",
          "Onde ficam o placar e os outros itens da tela, conforme a proporção escolhida. <recomp-color "
          "primary>Expandir</recomp-color> usa a proporção da janela do jogo." },
        { "Graphics API", "API gráfica" },
        { "Selects the graphics API to use.", "Qual API gráfica usar." },
        { "High Precision Framebuffer", "Imagem de alta precisão" },
        { "Sets whether to use a high precision framebuffer.", "Se as cores da imagem são guardadas com mais precisão." },
        { "Input Lag", "Atraso dos comandos" },
        { "How soon what you press shows on screen."
          "<br/>"
          "<b>Reduced:</b> each frame is shown at the screen's next refresh after the game has drawn it. "
          "<b>Original:</b> each frame waits for the console's screen refreshes, as on the console.",
          "Quanto tempo leva para o que você aperta aparecer na tela."
          "<br/>"
          "<b>Reduzido:</b> cada quadro aparece assim que o jogo termina de desenhá-lo. "
          "<b>Original:</b> cada quadro espera o tempo da tela do console, como no N64." },
        { "Console Grain", "Granulado do console" },
        { "The fine grain the console draws over some 3D and effects, such as the Millennium Star's burst."
          "<br/>"
          "<b>On:</b> drawn as on the console, a console pixel big. "
          "<b>Off:</b> a smooth picture.",
          "O granulado fino que o console desenha sobre alguns modelos 3D e efeitos, como o brilho da Millennium Star."
          "<br/>"
          "<b>Ligado:</b> como no console, com pontos do tamanho de um pixel do N64. "
          "<b>Desligado:</b> imagem lisa." },
        { "Background Colors", "Cores do fundo" },
        { "The colors of a board's background."
          "<br/>"
          "<b>Full Color:</b> every color the game stores for the picture, so skies and shadows blend smoothly. "
          "<b>Original:</b> the fewer colors the console shows, in visible steps.",
          "As cores do fundo de um tabuleiro."
          "<br/>"
          "<b>Todas as cores:</b> todas as que o jogo guarda para a imagem, com céus e sombras suaves. "
          "<b>Original:</b> as poucas que o console mostra, em faixas visíveis." },
        { "See-Through Models", "Modelos transparentes" },
        { "How a model Mario Party 2 draws see-through is drawn, such as what stands under Crane Game's beam, and the "
          "light the beam casts on the pipe."
          "<br/>"
          "<b>Smooth:</b> each pixel shows the model's nearest surface, blended once. "
          "<b>Original:</b> as on the console, where its surfaces overlap, at its seams and edges, it is blended twice, "
          "which draws light and dark lines over it, at a higher resolution as wide as at the console's.",
          "Como aparece um modelo transparente do Mario Party 2, como o que fica sob o raio de Crane Game e a luz que ele "
          "faz no cano."
          "<br/>"
          "<b>Suave:</b> cada pixel mostra só a superfície mais próxima, sem linhas. "
          "<b>Original:</b> como no console, com linhas claras e escuras onde as superfícies se sobrepõem." },
        { "Mini-Game Room Pictures", "Fotos da Mini-Game Room" },
        { "The pictures in the Mini-Game Room's Mario Party 1 and Mario Party 2 books, which the game takes on this PC as "
          "you play each minigame."
          "<br/>"
          "<b>On:</b> pictures are taken, kept on this PC and shown, each play's in place of the last one's. "
          "<b>Show Only:</b> the pictures you already have are shown and stay as they are, and no new one is taken. "
          "<b>Off:</b> none is taken, saved or shown, and those books have only words. Pictures you already have are kept.",
          "As fotos dos livros de Mario Party 1 e Mario Party 2 na Mini-Game Room, que o jogo tira neste PC enquanto você "
          "joga cada minigame."
          "<br/>"
          "<b>Ligado:</b> as fotos são tiradas, guardadas neste PC e mostradas, sempre a da última vez. "
          "<b>Só mostrar:</b> as fotos que você já tem aparecem e ficam como estão, sem tirar outras. "
          "<b>Desligado:</b> nenhuma é tirada, salva nem mostrada, e os livros têm só palavras. As que você já tem ficam "
          "guardadas." },
        { "Costumes on Boards", "Fantasias nos tabuleiros" },
        { "What the players wear in a party on Mario Party 1's and 3's boards."
          "<br/>"
          "<b>On:</b> a costume from Mario Party 2 on the boards that one fits, such as pirates on Yoshi's Tropical "
          "Island and Deep Bloober Sea. "
          "<b>Off:</b> their usual clothes, as in those games, in the minigames too. "
          "It changes the next time the board loads, such as after a minigame. Mario Party 2's own boards with costumes "
          "always have them.",
          "O que os jogadores vestem em uma festa nos tabuleiros de Mario Party 1 e 3."
          "<br/>"
          "<b>Ligado:</b> uma fantasia do Mario Party 2 nos tabuleiros que combinam com ela, como piratas em Yoshi's "
          "Tropical Island e Deep Bloober Sea. "
          "<b>Desligado:</b> as roupas de sempre, como nesses jogos, também nos minigames. "
          "Muda na próxima vez que o tabuleiro carregar, como depois de um minigame. Os tabuleiros do próprio Mario Party "
          "2 que têm fantasias sempre as usam." },
        { "Costumes in Minigames", "Fantasias nos minigames" },
        { "What the players wear in the minigames of a party, where they wear an outfit from the coin bank or the "
          "board has costumes: five of Mario Party 2's, and those of Mario Party 1's and 3's that Costumes on "
          "Boards dresses."
          "<br/>"
          "<b>Off:</b> their usual clothes, as in Mario Party 2. "
          "<b>On:</b> what they wear on the board, in every game's minigames. A minigame that dresses the players itself still "
          "does. It changes from the next minigame on.",
          "O que os jogadores vestem nos minigames de uma festa, quando usam uma roupa do banco de moedas ou o tabuleiro "
          "tem fantasias: cinco do Mario Party 2 e os de Mario Party 1 e 3 que a opção Fantasias nos tabuleiros veste."
          "<br/>"
          "<b>Desligado:</b> as roupas de sempre, como no Mario Party 2. "
          "<b>Ligado:</b> o que vestem no tabuleiro, nos minigames de todos os jogos. Um minigame que tem roupas próprias "
          "continua com elas. Muda a partir do próximo minigame." },
        { "2D Backgrounds", "Fundos 2D" },
        { "How 320x240 2D backgrounds (board events and intros) are displayed in widescreen.<br/>"
          "<b>Zoom to Fill:</b> zooms 2D backgrounds to fill the widescreen viewport. "
          "<b>4:3:</b> keeps original 4:3 pillarboxing.",
          "Como os fundos 2D de 320x240 (eventos e aberturas dos tabuleiros) aparecem em tela larga.<br/>"
          "<b>Preencher a tela:</b> aumenta o fundo até preencher a tela larga. "
          "<b>4:3:</b> mantém o 4:3 original, com barras pretas dos lados." },

        // ---- Sound ----
        { "Main Volume", "Volume principal" },
        { "Controls the main volume of the game.", "O volume geral do jogo." },

        // ---- Controls ----
        { "Start", "Start" },
        { "C Up", "C cima" },
        { "C Down", "C baixo" },
        { "C Left", "C esquerda" },
        { "C Right", "C direita" },
        { "D-Pad Up", "Direcional cima" },
        { "D-Pad Down", "Direcional baixo" },
        { "D-Pad Left", "Direcional esquerda" },
        { "D-Pad Right", "Direcional direita" },
        { "Up", "Cima" },
        { "Down", "Baixo" },
        { "Left", "Esquerda" },
        { "Right", "Direita" },
        { "Fast-Forward", "Avanço rápido" },
        { "Rewind", "Voltar no tempo" },
        { "Save State", "Salvar estado" },
        { "Load State", "Carregar estado" },
        { "Toggle Menu", "Abrir menu" },
        { "Accept (Menu)", "Confirmar (menu)" },
        { "Back (Menu)", "Voltar (menu)" },
        { "Apply (Menu)", "Aplicar (menu)" },
        { "Tab Left (Menu)", "Aba à esquerda (menu)" },
        { "Tab Right (Menu)", "Aba à direita (menu)" },
        { "Open or close this configuration menu from in game.", "Abre ou fecha este menu durante o jogo." },
        { "In the recomp interface, performs the action for the currently highlighted item. Like pressing a button, or toggling a switch.",
          "Nestes menus, usa o item selecionado, como apertar um botão ou mudar uma opção." },
        { "In the recomp interface, returns to the header or backs out to a previous menu.",
          "Nestes menus, volta ao topo ou ao menu anterior." },
        { "In the recomp interface, if changes are made to a configuration that requires applying your settings, this will apply the current changes.",
          "Nestes menus, aplica as mudanças nas configurações que precisam disso." },
        { "In the recomp interface, switches the active tab to the one on the left of the current tab.",
          "Nestes menus, vai para a aba à esquerda." },
        { "In the recomp interface, switches the active tab to the one on the right of the current tab.",
          "Nestes menus, vai para a aba à direita." },
        { "Menu Inputs", "Botões dos menus" },
        { "Player {}", "Jogador {1}" },
        { "Profile", "Perfil" },
        { "Edit Profile", "Editar perfil" },
        { "Editing: {}", "Editando: {1!}" },
        { "Assign players", "Definir jogadores" },
        { "Assign Players", "Definir jogadores" },
        { "Keep players", "Manter jogadores" },
        { "Retry", "Tentar de novo" },
        { "Reassign", "Refazer" },
        { "Confirm", "Confirmar" },
        { "Reset to defaults", "Restaurar padrão" },

        // ---- Mods ----
        { "You have no mods. Go get some!", "Você não tem mods." },
        { "Install Mods", "Instalar mods" },
        { "Open Mods Folder", "Abrir pasta de mods" },
        { "Configure", "Configurar" },
        { "Authors: {}", "Autores: {1}" },
        { "A currently enabled mod requires this mod", "Um mod ligado precisa deste" },
        { "Installing Mods", "Instalando mods" },
        { "Please Wait", "Aguarde" },
        { "Error Installing Mods", "Erro ao instalar mods" },
        { "Overwrite Mods?", "Substituir os mods?" },
        { "Overwrite", "Substituir" },
        { "Unable to install {} to mod directory.", "Não foi possível instalar {1} na pasta de mods." },
        { "Failed to install {} to mod directory.", "Não foi possível instalar {1} na pasta de mods." },
        { "Unable to write to mod directory.", "Não foi possível gravar na pasta de mods." },
        { "{} is not a mod.", "{1} não é um mod." },
        { "{} is not a valid zip or mod.", "{1} não é um zip nem um mod válido." },
        { "No mods found in {}.", "Nenhum mod encontrado em {1}." },
        { "{} is made for another game ({}) and can't be installed here.",
          "{1} é de outro jogo ({2}) e não pode ser instalado aqui." },

        // ---- What's New and updates (src/update_page.cpp, src/updater.cpp) ----
        { "What's New", "Novidades" },
        { "Update to {}", "Atualizar para {1}" },
        { "Version {} is out", "Saiu a versão {1}" },
        { "Update and Restart", "Atualizar e reiniciar" },
        { "Open the Release Page", "Abrir a página da versão" },
        { "Looking for a newer version...", "Procurando uma versão mais nova..." },
        { "Could not look for a newer version: {}. You have version {}.",
          "Não foi possível procurar uma versão mais nova: {1!}. Você tem a versão {2}." },
        { "Downloading: {} of {} MB", "Baixando: {1} de {2} MB" },
        { "Checking the download and putting it in place...", "Conferindo o que foi baixado e instalando..." },
        { "Done. Starting the new version...", "Pronto. Abrindo a nova versão..." },
        { "{} You still have version {}, as it was.", "{1!} Você continua com a versão {2}, como estava." },
        { "You have the newest version, {}.", "Você tem a versão mais nova, {1}." },
        { "You have version {}. Update downloads the new one ({} MB), puts it in this one's place and starts it. Your saves, settings, ROMs and mods stay.",
          "Você tem a versão {1}. Atualizar baixa a nova ({2} MB), instala no lugar desta e a abre. Seus saves, "
          "configurações, ROMs e mods continuam." },
        { "You have version {}. Update it in the launcher you started it from.",
          "Você tem a versão {1}. Atualize pelo programa que abriu o jogo." },
        { "You have version {}. The new one is on the release page.",
          "Você tem a versão {1}. A nova está na página da versão." },
        { "GitHub didn't answer ({})", "o GitHub não respondeu ({1})" },
        { "GitHub answered HTTP {}", "o GitHub respondeu HTTP {1}" },
        { "GitHub's answer can't be read", "a resposta do GitHub não pôde ser lida" },
        { "the connection was lost ({})", "a conexão caiu ({1})" },

        // ---- Multiplayer Online (the engine's src/netplay/menu.cpp) ----
        { "Up to 4 people in all, and more than one can play on the same PC. Everyone needs the same version of the game.",
          "Até 4 pessoas no total, e mais de uma pode jogar no mesmo PC. Todos precisam ter a mesma versão do jogo." },
        { "Your name", "Seu nome" },
        { "Return to your match", "Voltar para a partida" },
        { "Did your game close? The others wait 1 minute for you.",
          "Seu jogo fechou? Os outros esperam você por 1 minuto." },
        { "Create room", "Criar sala" },
        { "Join room", "Entrar na sala" },
        { "Direct connection (advanced)", "Conexão direta (avançado)" },
        { "Direct connection", "Conexão direta" },
        { "Type the code your friend sent you.", "Digite o código que seu amigo mandou." },
        { "Room code", "Código da sala" },
        { "Paste", "Colar" },
        { "Join", "Entrar" },
        { "Without a room code: whoever hosts needs this UDP port open to the internet, and the others type the host's address.",
          "Sem código de sala: quem cria precisa ter esta porta UDP aberta para a internet, e os outros digitam o endereço "
          "de quem criou." },
        { "UDP port", "Porta UDP" },
        { "Host", "Criar" },
        { "Host's address", "Endereço do anfitrião" },
        { "The port is a number from 1 to 65535.", "A porta é um número de 1 a 65535." },
        { "Opening a room…", "Abrindo a sala…" },
        { "Joining {}…", "Entrando em {1}…" },
        { "Joining room {}…", "Entrando na sala {1}…" },
        { "Your room", "Sua sala" },
        { "The room", "A sala" },
        { "Copy", "Copiar" },
        { "Copied", "Copiado" },
        { "Couldn't copy", "Não copiou" },
        { "Send this code to your friends. They choose Multiplayer Online, then Join room.",
          "Mande este código para seus amigos. Eles escolhem Multiplayer online e depois Entrar na sala." },
        { "Waiting for the host to answer…", "Esperando o anfitrião responder…" },
        { "HOST", "ANFITRIÃO" },
        { "HOST, YOU", "ANFITRIÃO, VOCÊ" },
        { "YOU", "VOCÊ" },
        { "Checking the game… ({} ms)", "Conferindo o jogo… ({1} ms)" },
        { "A different game ({} ms)", "Jogo diferente ({1} ms)" },
        { "Ready! ({} ms)", "Pronto! ({1} ms)" },
        { "Not ready ({} ms)", "Não está pronto ({1} ms)" },
        { "Remove", "Remover" },
        { "Bot", "Bot" },
        { "Played by the game", "Controlado pelo jogo" },
        { "Bot (played by the game)", "Bot (do jogo)" },
        { "On the same PC", "No mesmo PC" },
        { "Players on this PC", "Jogadores neste PC" },
        { "{} and {} can't reach each other directly: their pads will go through the host, which adds input delay for both.",
          "{1!} e {2!} não conseguem se conectar diretamente: os comandos deles vão passar pelo anfitrião, o que aumenta "
          "o atraso para os dois." },
        { "{} (you)", "{1} (você)" },
        { "Ready", "Pronto" },
        { "Not ready", "Cancelar pronto" },
        { "Leave", "Sair" },
        { "Input delay", "Atraso" },
        { "Auto, the least that doesn't stall", "Auto, o menor que não trava" },
        { "At least {} frame", "Pelo menos {1} quadro" },
        { "At least {} frames", "Pelo menos {1} quadros" },
        { "Save", "Save" },
        { "Your save (every player plays on a copy of it)", "O seu (todos jogam em uma cópia dele)" },
        { "A new save", "Um save novo" },
        { "A copy of the host's save (yours is untouched)", "Uma cópia do save do anfitrião (o seu não muda)" },
        { "Your game differs from the host's:", "Seu jogo é diferente do jogo do anfitrião:" },
        { "Wait for your friends, or start now against bots.", "Espere seus amigos ou comece agora contra bots." },
        { "Waiting for players to join.", "Esperando os jogadores entrarem." },
        { "Checking {}'s game.", "Conferindo o jogo de {1}." },
        { "{}'s game differs from yours.", "O jogo de {1} é diferente do seu." },
        { "Waiting for {} to be ready.", "Esperando {1} ficar pronto." },
        { "{} has no controller port.", "{1} está sem controle na partida." },
        { "Players join at {}. {}", "Os jogadores entram em {1}. {2!}" },
        { "Players join at {}, or on this network at {}. {}", "Os jogadores entram em {1}, ou nesta rede em {2}. {3!}" },
        { "Your router opened UDP port {} (UPnP).", "Seu roteador abriu a porta UDP {1} (UPnP)." },
        { "Your router opened UDP port {} (UPnP), as another PC has UDP port {}.",
          "Seu roteador abriu a porta UDP {1} (UPnP), pois outro PC está com a {2}." },
        { "Your router opened UDP port {} (UPnP), but another router is in front of it (or your internet company's), and that one must send the port on to it too.",
          "Seu roteador abriu a porta UDP {1} (UPnP), mas há outro roteador na frente dele (ou o do seu provedor), que "
          "também precisa redirecionar a porta." },
        { "UPnP could not open the port: {}. Forward UDP port {} to this PC on your router by hand.",
          "O UPnP não conseguiu abrir a porta: {1}. Redirecione a porta UDP {2} para este PC no seu roteador." },
        { "Your router must send UDP port {} to this PC.", "Seu roteador precisa enviar a porta UDP {1} para este PC." },

        // coming back to a match
        { "Returning to the match", "Voltando para a partida" },
        { "It goes on from the start of the last turn, as soon as everyone is here.",
          "Ela continua do começo da última rodada, assim que todos voltarem." },
        { "It starts again from the title, as soon as everyone is here.",
          "Ela recomeça da tela de título, assim que todos voltarem." },
        { "Here!", "Chegou!" },
        { "Waiting…", "Esperando…" },
        { "Starting…", "Começando…" },
        { "Waiting for {}… {} s", "Esperando {1}… {2} s" },
        { "That match is over.", "Essa partida já acabou." },
        { "The match couldn't start again.", "A partida não conseguiu recomeçar." },
        { "{} didn't come back in time, so the match is over for everyone.",
          "{1!} não voltou a tempo, e a partida acabou para todos." },
        { "Couldn't return to the match: {}", "Não foi possível voltar para a partida: {1!}" },

        // over a match
        { "Waiting for the other players…", "Esperando os outros jogadores…" },
        { "Waiting for {} to come back… {} s", "Esperando {1!} voltar… {2} s" },
        { "A player", "Um jogador" },
        { "The games differed for a moment, and were mended.",
          "Os jogos ficaram diferentes por um momento e foram acertados." },
        { "The games differed, so the match went back to the start of the turn.",
          "Os jogos ficaram diferentes, e a partida voltou ao começo da rodada." },
        { "Online", "Online" },
        { "The match is over", "A partida acabou" },
        { "Can't join", "Não foi possível entrar" },
        { "The match couldn't be joined: {}", "Não foi possível entrar na partida: {1!}" },
        { "The match couldn't go on: {}", "A partida não pôde continuar: {1!}" },
        { "The match couldn't start: {}", "A partida não pôde começar: {1!}" },
        { "The host ended the match", "O anfitrião encerrou a partida" },
        { "The host stopped answering", "O anfitrião parou de responder" },
        { "A player stopped answering", "Um jogador parou de responder" },
        { "A player didn't answer during a restart", "Um jogador não respondeu durante o recomeço" },
        { "The host didn't answer during a restart", "O anfitrião não respondeu durante o recomeço" },
        { "Player {} left the match", "O jogador {1} saiu da partida" },
        { "You left the match", "Você saiu da partida" },
        { "The game went out of step and couldn't be repaired",
          "Os jogos ficaram diferentes e não foi possível acertar" },
        { "The host refused to start: your game differs from the host's.",
          "O anfitrião não pôde começar: seu jogo é diferente do dele." },
        { "not every player connected in time", "nem todos os jogadores conectaram a tempo" },
        { "no answer from the host at {}", "o anfitrião em {1} não respondeu" },
        { "can't open UDP port {}", "não foi possível abrir a porta UDP {1}" },

        // why a room can't be opened or joined
        { "The match has already started.", "A partida já começou." },
        { "This room waits for a match's own players.", "Esta sala espera só os jogadores da partida." },
        { "The room is full.", "A sala está cheia." },
        { "The host closed the room.", "O anfitrião fechou a sala." },
        { "The host removed you from the room.", "O anfitrião tirou você da sala." },
        { "You left the room.", "Você saiu da sala." },
        { "The host stopped answering.", "O anfitrião parou de responder." },
        { "No answer from {}. Check the address, and that the host's port is open (forwarded on the router, or opened by UPnP).",
          "{1} não respondeu. Confira o endereço e se a porta do anfitrião está aberta (redirecionada no roteador ou aberta "
          "por UPnP)." },
        { "Port {} can't be opened: another program may be using it.",
          "Não foi possível abrir a porta {1}: outro programa pode estar usando." },
        { "No network socket could be opened.", "Não foi possível usar a rede." },
        { "\"{}\" isn't an address: it is the host's address and port, like 203.0.113.5:7100.",
          "\"{1}\" não é um endereço: digite o endereço e a porta do anfitrião, como 203.0.113.5:7100." },
        { "\"{}\" has a mistake in it: check it against the host's room code.",
          "\"{1}\" tem um erro: confira com o código do anfitrião." },
        { "\"{}\" isn't a room code: one is 12 letters and digits, like K7PM-4XQ2-HT9C.",
          "\"{1}\" não é um código de sala: ele tem 12 letras e números, como K7PM-4XQ2-HT9C." },
        { "No room with the code {} is open: the host may have closed it, or the code is another one.",
          "Não há sala aberta com o código {1}: ela pode ter sido fechada, ou o código é outro." },
        { "The room's mailbox ({}) can't be reached: {}. Host or join by address and port instead.",
          "Não foi possível falar com o serviço que acha a sala ({1}): {2!}. Tente de novo daqui a pouco, ou use a conexão "
          "direta." },
        { "the mailbox's server didn't answer ({})", "ele não respondeu ({1})" },
        { "the mailbox's server answered HTTP {}", "ele respondeu HTTP {1}" },
        { "the mailbox's server ended the stream", "ele encerrou a conexão" },
        { "room codes need libcurl (the libcurl4 package), which this system doesn't have",
          "os códigos de sala precisam da libcurl (o pacote libcurl4), que este sistema não tem" },
        { "The network socket failed while joining. Join by address and port instead.",
          "A rede falhou ao entrar na sala. Tente de novo, ou use a conexão direta." },
        { "No reply got through in time. A firewall may be in the way: let UDP port 7100 in on both PCs and try again. If it stays so, have another player create the room. (Tried: {}; nothing came.)",
          "Nenhuma resposta chegou a tempo. Um firewall pode estar bloqueando: libere a porta UDP 7100 nos dois PCs e tente "
          "de novo. Se continuar assim, peça para outro jogador criar a sala. (Tentativas: {1!}; nada chegou.)" },
        { "No reply got through in time. A firewall may be in the way: let UDP port 7100 in on both PCs and try again. If it stays so, have another player create the room. (Tried: {}; they reach this PC, but it doesn't reach them.)",
          "Nenhuma resposta chegou a tempo. Um firewall pode estar bloqueando: libere a porta UDP 7100 nos dois PCs e tente "
          "de novo. Se continuar assim, peça para outro jogador criar a sala. (Tentativas: {1!}; o outro PC chega a este, "
          "mas este não chega ao outro.)" },
        { "internet, provider", "internet, provedor" },
        { "internet, provider, IPv6", "internet, provedor, IPv6" },
        { "{} gives each connection its own port (a symmetric NAT), so joining without port forwarding could not get through. Join by address and port instead, with the host's port forwarded (or opened by UPnP).",
          "{1!}: cada conexão sai por uma porta diferente (NAT simétrico), e não dá para entrar sem redirecionar a porta. "
          "Use a conexão direta, com a porta do anfitrião redirecionada (ou aberta por UPnP)." },
        { "Both routers", "Os dois roteadores" },
        { "Your router", "O seu roteador" },
        { "The other player's router", "O roteador do outro jogador" },
        { "{} could not reach a STUN server, so its public address is unknown. Join by address and port instead.",
          "{1!} não conseguiu descobrir o seu endereço na internet. Use a conexão direta." },
        { "This PC", "Este PC" },
        { "The other player's PC", "O PC do outro jogador" },

        // how a game differs from the host's
        { "Your game sent a game check this host can't read: another version?",
          "O anfitrião não conseguiu conferir o seu jogo: a versão é outra?" },
        { "You have a different game program ({}) from the host's ({})",
          "A versão do seu jogo ({1}) é diferente da do anfitrião ({2})" },
        { "You have a different ROM from the host's", "Sua ROM é diferente da do anfitrião" },
        { "You don't have the mod {} turned on (the host has it)", "Você não ligou o mod {1} (o anfitrião ligou)" },
        { "You have the mod {} turned on; the host doesn't", "Você ligou o mod {1}; o anfitrião não" },
        { "You have the same mods as the host, but in a different order",
          "Você tem os mesmos mods do anfitrião, mas em outra ordem" },
        { "You have {} set to {}; the host has {}", "{1!} está em {2!} no seu jogo e em {3!} no do anfitrião" },
    };
}
