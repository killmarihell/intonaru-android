# HANDOFF — INTONARUMORI MOBILE (Android)

> Para o modelo que assumir: leia este arquivo inteiro antes de mexer. Ele basta.
> O usuario fala portugues (Brasil). Responda em portugues, simples e direto.

## 0. O pedido (palavras do usuario, resumidas)
Portar o app de 3DS **INTONARUMORI 1.1** (feito antes com ele; zip `intonarumori_1_1_final.zip`) para **celular**,
como app **instalavel** (ele aceita compilar no GitHub com ajuda). **Remover a bateria e o ambiente**:
um app so de **noise**, com todas as funcoes de noise: a primeira tela, a segunda com os **60 cards**,
boas opcoes de **volume** e **gravar**, **start/stop** (abre com o som PARADO), a **mesma interface**, so readaptada.
Botoes fisicos do 3DS viram botoes na tela. Planejar, dizer quantos passos sao, e a cada passo fazer um
handoff muito explicado.

## 1. Decisoes tomadas (o usuario foi avisado e pode mudar)
- Plataforma: **Android** (APK). minSdk 29 (Android 10+), targetSdk/compileSdk 34.
- CARDS: decisao FINAL do usuario: "faca 30 mesmo, mantenha igual ao app". CDX-H = os 30 demonios, som identico.
- "bateria": removidos a bateria musical (DRM/groove) E o indicador de bateria do aparelho.
- Motor C **igual** ao do 3DS (32728 Hz); Android so e uma casca (Java + JNI). Sem bibliotecas externas.

## 2. Plano: 6 passos
1. [FEITO] Base so noise (core/), testes no PC.
2. [FEITO] Nucleo do app (core/app.c): estado, mixagem, start/stop, volumes, REC, reproducao.
3. [FEITO] Tela 1 (core/ui.c): arte da tela de cima + controles harsh, multitoque, editor de parametros.
4. [FEITO] Tela 2: 30 cards; telas WAV e SET.
5. [FEITO] Casca Android (android/): Activity, AudioTrack, JNI, CMake, Gradle, exportar/compartilhar WAV.
6. [FEITO] GitHub Actions (APK), chave de assinatura, README com instalacao, revisao final.

## 2b. Correcoes do usuario (durante o passo 2)
- "tire amb, cdx-a e drm" -> abas finais: **HSH, CDX-H, WAV, SET**. O editor e sub-vista do HSH (como no 3DS).
- Sobre os cards: primeiro ele disse 60; o zip tem 30. Decisao final: **30, iguais ao app** (as "faces II" foram removidas).
- "mude algumas coisas do set que tao associadas ao ds e adapte ao android": SET = SMOOTH, SPRING, LITE,
  STICK (OFF/TOUCH/TILT/BOTH, no lugar do Circle Pad/C-Stick), BURST/MUTE (HOLD/LATCH, novo), AUTO MUT, DAMAGE,
  DMG CHAR, SCREEN ON (novo), VIBRATE (novo). Sairam HOLD Y, JOURNEY, ALIVE e textos de SD.

## 3. Como validar
`make host` -> compila `core/` + cada `host/test_*.c` com ASAN/UBSAN. Tem que acabar em "TUDO OK".
Neste ambiente **nao ha SDK/NDK do Android** nem internet para baixar: o APK so e gerado no GitHub.
Seja honesto sobre isso.

## 4. Passo 1 (feito) — o que existe
- `core/synth.c/.h`, `damage.c/.h`, `rec.c/.h`, `gfx.c/.h`, `mathx.h`, `goetia.c/.h`: copiados SEM mudanca do 3DS.
- `core/art.c` : cortadas as cenas antigas (nao usadas: sigilos as substituiram) e as de ambient; ficaram
  `art_display` (osciloscopio + Hz), `art_intro` (abertura; legenda "NOISE INSTRUMENT", "MOBILE") e `art_accent`.
- `core/art.h`, `core/surf.h`: novos. `Surf` = framebuffer RGB565 **coluna a coluna, origem embaixo** (formato
  do 3DS: pixel (x,y) = `px[x*h + (h-1-y)]`). Mantido de proposito.
- Licenca: goetia vem do NOIZ DEMONS (GPL-3.0) -> projeto GPL-3.0; gfx/mathx do h1 (MIT, core/LICENSE-h1.txt).

## 5. Referencia do original (3DS) que precisa ser reproduzida
Do `source/main.c` do 3DS (zip original):
- Abre no preset slot 15 (ASMODEUS), pad XY = `patch_xy(15,..)`, som parado.
- `demon_load(k)`: se `demon_preset(k)>=0` -> `patch_preset`; senao `patch_seed(k*7919+13)`,
  `patch_preset(k/2)`, `patch_summon(depth do demonio)`, e restaura semente aleatoria. XY = `patch_xy(preset ou k/2)`.
- SUMMON: demonio aleatorio + `patch_summon(depth)`; preset=-1. MUTATE: `patch_mutate`.
- X segurado = BURST; Y segurado = MUTE. Setas = demonio anterior/proximo (30).
- SET: SMOOTH (suaviza o pad: `al = 1-0.85*smooth`), SPRING (pad volta ao soltar), LITE (sem mascara VFD,
  menos quadros), STICKS (circle pad: X=bend, Y=drive, zona morta .12), AUTO-MUT (10/20/40 s),
  DAMAGE e DMG CHAR (mix final).
- EDIT: 5 modulos de `synth.h` (`modules[]`), valor continuo = slider, 2..4 opcoes = botoes, 5+ = < valor >.
- WAV: gravar `REC_nnnn.wav`, tocar, renomear (15 chars, sem \ / : * ? " < > |), apagar com 2 toques.

## 6. Passo 2 (feito) — core/app.c e app.h
- `App` guarda todo o estado. Abre no preset 15 (card 29), PARADO (`running=0`).
- Audio (`app_audio`): synth -> DAMAGE -> fade start/stop -> GAIN (0..200%, limitador so acima de 100%) ->
  rec_push (grava o que se ouve, com GAIN) -> soma a reproducao de WAV (`wavvol`, 0.8 = 100%).
  Parado nao renderiza nem grava (igual ao pause do 3DS); WAV toca mesmo parado.
- Travas: `flock` (disco) antes de `alock` (estado/audio).
- Cards: 0..29 identicos ao `demon_load` do 3DS (testado: soam, estaveis, diferentes).
- WAV: ate 200 arquivos em `<dir>/rec`, mais novo primeiro; renomear com as regras do 3DS.
- Ajustes persistem em `<dir>/settings.dat` (smooth, damage, char, gain, wavvol, volume, mut, spring, lite, automut, stickmode, latch, screen_on, vibrate).
- `app_background`: para o som, fecha a gravacao e a reproducao, salva ajustes.
- STICKS do 3DS vira um stick virtual na tela (campos `bend`, `xdrive`); HOLD-Y some (ha botao START/STOP);
  JOURNEY e ALIVE eram do ambient (removidos).
- Teste: host/test_app.c.

## 7. Passos 3 e 4 (feitos) — core/ui.c, ui.h, draw.c, draw.h
- `draw.c/h`: primitivas, fonte 5x7 e paleta K_* extraidas SEM mudanca do ui.c do 3DS.
- Canvas logico 400 x H (H = 760..920, o Android escolhe pelo formato da tela e centraliza com bordas pretas).
- Fixo: cabecalho (status + anunciadores PL RC PA MU BU), abas HSH/CDX-H/WAV/SET, rodape START/STOP + REC.
- HSH tocar: sigilo + osciloscopio/Hz, 4 cartoes, VU, < nome >, pad XY, MUTATE/SUMMON/EDIT, BURST, STICK,
  MUTE, VOLUME (synth) e GAIN (mix final, 0..200%, encaixa em 100%).
- HSH editar: 5 modulos + "< PAD"; slider / pills / < > como no 3DS. Voltar do Android tambem sai.
- CDX-H: 30 cards 6x5. Tocar num card carrega E liga o som (como no 3DS).
- WAV: lista com rolagem por arrasto, PLAY/RENAME/DELETE (2 toques)/SHARE, volume de reproducao.
- RENAME e SHARE sao pedidos (`u->request`) que o Android atende. `u->haptic` pede vibracao.
- Multitoque: ate 10 dedos, cada um com seu controle (`u->ptr`).
- Desenho e toque usam as mesmas funcoes `r_*`. **Ao mudar layout, mude so elas.**
- host/test_ui.c: toca em tudo pelas areas reais, multitoque, 6000 toques aleatorios; gera build/*.ppm
  (converter com PIL para olhar). Capturas conferidas visualmente em 760 e 860.

## 8. Passo 5 (feito) — android/
- `app/src/main/cpp/jni.c` (so ponte) + `CMakeLists.txt` (compila `core/*.c`, -O2, paginas de 16 KB).
- Java em `app/src/main/java/br/mjcdn/intonarumori/`: `Native` (funcoes C), `MainActivity` (ciclo de vida, tela cheia,
  voltar, dialogos, inclinacao, foco de audio, fone desconectado = para), `SynthView` (bitmap 400xH, 30 q/s,
  15 em LITE, multitoque), `AudioEngine` (AudioTrack 32728 Hz + thread de disco), `Recordings` (copia para
  Musica/INTONARUMORI via MediaStore).
- Ao sair da tela: o som PARA, a gravacao e fechada, ajustes salvos. Nao ha som em segundo plano (precisaria
  de um servico em primeiro plano; ideia futura).
- `frame()` devolve bits: 0-1 pedido (rename/share), 2 vibrar, 3 tela ligada, 4 inclinacao, 5 LITE.
- Sem AndroidX / bibliotecas externas. `app/pessoal.keystore` (senha `intonarumori`) = chave fixa de uso pessoal.
  NAO trocar: senao a versao nova nao instala por cima. Nao serve para publicar em loja (e publica no repo).
- Verificacao sem SDK: `sh host/android-check/run.sh` (Java contra imitacoes das classes + JNI real na JVM com
  -Xcheck:jni). Passou. Isso NAO prova que o Gradle/NDK compilam nem que roda num aparelho.

## 9. Passo 6 (feito) — entrega
- `.github/workflows/build.yml`: dois jobs independentes. `checks` = `make host` + `host/android-check/run.sh`.
  `apk` = JDK 17, `android-actions/setup-android`, `sdkmanager` (platform 34, build-tools 34.0.0, **NDK 26.1.10909125**,
  cmake 3.22.1), Gradle **8.9** via `gradle/actions/setup-gradle` (NAO ha `gradlew` no repo: o ambiente nao tinha Gradle),
  `gradle -p android assembleRelease`, confere com `apksigner verify`, envia o artefato `INTONARUMORI-apk`
  (`INTONARUMORI-mobile.apk`). Tag `v*` anexa o APK numa release.
- `android/app/build.gradle`: `ndkVersion "26.1.10909125"` fixado (igual ao workflow; e o padrao do AGP 8.5.2).
- `.gitignore` (NAO ignora `pessoal.keystore`), `LICENSE` (GPL-3 completo), `README.md` (instalacao passo a passo, para iniciante).
- Revisao final: `make host` = TUDO OK (app, engine, ui). `gcc -O2 -Wall -Wextra` nos 9 `.c` do core = 0 avisos.
  Includes do core so usam o que o Bionic tem. Nenhuma permissao extra e necessaria (haptico via View, MediaStore no Android 10+).
- **NAO verificado (sem SDK/NDK/javac/Gradle/internet neste ambiente):** o build Gradle/NDK real, o `android-check/run.sh`
  (precisa de `javac`; so havia JRE) e qualquer execucao em aparelho. O primeiro build no GitHub pode falhar por detalhe de
  versao; se falhar, pedir ao usuario o texto do erro da aba Actions e corrigir. `android-check` roda em `bash`/`sh` na raiz.
- Proximos passos possiveis (nao pedidos): servico em primeiro plano (som com a tela apagada), `gradlew` no repo,
  icone adaptativo, traducao.

## 10. Rodada de melhorias (itens 4, 5, 6 + cards + latencia + aviso + icone) — FEITA
Estado em cada item (atualize esta lista se continuar):
- [FEITO] Cards mais separados: `r_card` em core/ui.c agora e {x=7+col*65, w=61}: folga de 4 px entre colunas
  (antes 2) e 4 px entre linhas, margem 7 dos dois lados. Desenho e toque usam a mesma funcao. `make host` = TUDO OK (app, engine, ui).
- [FEITO] Baixa latencia: `AudioEngine` pede `PERFORMANCE_MODE_LOW_LATENCY`. E so um PEDIDO: a 32728 Hz o Android
  reamostra e pode nao dar o caminho rapido de verdade. Se o pad XY ficar atrasado no aparelho, o proximo passo e Oboe/AAudio.
- [FEITO] Aviso de volume: `MainActivity.warnVolume()` (AlertDialog, so na 1a abertura, lembra em SharedPreferences "aviso"/"volume_ok").
  Sem teto de GAIN novo (nao pedido).
- [FEITO] Icone novo no tema REAL do app (preto avermelhado + vermelho VFD + branco-rosado; o icone antigo laranja/ciano nao combinava):
  sigilo ASMODEUS pontilhado (VFD) sobre fundo de "espectro de ruido" vermelho apagado. Arte gerada com o proprio codigo de desenho:
  `host/make_icon.c` (+ `host/make_icon.py` gera os PNGs). Icone ADAPTATIVO: `mipmap-anydpi-v26/ic_launcher.xml` e `ic_launcher_round.xml`
  (background = ic_launcher_background.png, foreground = ic_launcher_foreground.png, so xxxhdpi), `roundIcon` no manifesto,
  `ic_launcher.png` (192, legado). Conferido visualmente com mascara circular e arredondada (zona segura ok). colors.xml removido.
- [FEITO] `host/android-check/stubs_gen.py` atualizado para as novas chamadas (SharedPreferences, setMessage/setCancelable, setPerformanceMode).
- [FEITO] Java compilado de verdade contra os stubs com `java -m jdk.compiler/com.sun.tools.javac.Main` (saida 0, `-Xlint:all` sem avisos),
  usando as 40 classes imitadas de `stubs_gen.py`. Isso prova sintaxe/tipos contra as ASSINATURAS imitadas, nao contra o Android real.
  O teste JNI completo (`run.sh`) continua impossivel aqui (falta jni.h; so ha JRE).
- [FEITO] Item 4 — versao pela tag: `build.gradle` le `-PappVersion` / `-PappCode`; o workflow define `APP_VERSION` (tag `v1.2` -> 1.2;
  sem tag -> `1.0-build<N>`) e `versionCode = GITHUB_RUN_NUMBER`. `gradlew`: impossivel gerar offline (gradle-wrapper.jar e binario);
  o workflow tem passo opcional que gera o wrapper e sobe o artefato `gradle-wrapper-opcional`; se `android/gradlew` existir no repo,
  o build passa a usa-lo (`sh ./gradlew`). Gradle continua fixado em 8.9.
- [FEITO] Item 6 — assinatura por Secrets OPCIONAL: `build.gradle` usa `INTONARUMORI_KEYSTORE` / `_STORE_PASSWORD` / `_KEY_ALIAS` /
  `_KEY_PASSWORD` se existirem e nao forem vazias; o workflow decodifica o Secret `KEYSTORE_BASE64` (+ `KEYSTORE_PASSWORD`, `KEY_ALIAS`,
  `KEY_PASSWORD`). Sem Secrets = `pessoal.keystore` como antes. A chave padrao NAO foi trocada (trocar quebra a atualizacao por cima).
  README explica como criar a chave propria e o aviso de perda das gravacoes ao trocar.
- [FEITO] README e este handoff atualizados; YAML do workflow validado com PyYAML (1 erro de `: ` em nome de passo achado e corrigido);
  logica de shell da versao testada em bash.
- NAO verificado (igual antes): build Gradle/NDK real, o workflow no GitHub, execucao em aparelho (latencia real, audio, aviso, icone no launcher).
- Proximos passos possiveis: testar no celular e reportar erros do Actions; servico em primeiro plano (som com tela apagada);
  Oboe/AAudio se a latencia incomodar; teto opcional de GAIN.
