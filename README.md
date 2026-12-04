# INTONARUMORI MOBILE

Instrumento de **harsh noise** para Android. É a versão de celular do INTONARUMORI 1.1 do Nintendo 3DS:
mesmo motor de som (em C, 32728 Hz), mesma interface, só readaptada para a tela de toque.
Sem bateria musical, sem ambiente: só noise.

Abre com o som **parado**. Toque em **START** para começar.

> **Cuidado com o ouvido:** harsh noise é muito alto. Na primeira abertura o app mostra um aviso. Comece com o volume do celular baixo, principalmente com fone.

## O que tem

- **HSH** (tela principal): osciloscópio, pad XY, MUTATE / SUMMON / EDIT, BURST, MUTE, STICK, VOLUME e GAIN.
  EDIT abre os 5 módulos do sintetizador (slider, botões ou < valor >).
- **CDX-H**: os 30 demônios (cards 6x5). Tocar num card carrega e liga o som.
- **WAV**: gravações (`REC_nnnn.wav`). Tocar, renomear, apagar (2 toques), compartilhar, volume de reprodução.
- **SET**: SMOOTH, SPRING, LITE, STICK (OFF / TOUCH / TILT / BOTH), BURST/MUTE (HOLD / LATCH), AUTO MUT,
  DAMAGE, DMG CHAR, SCREEN ON, VIBRATE.
- **START/STOP** e **REC** sempre no rodapé. GAIN vai de 0 a 200% (acima de 100% entra um limitador).
- Multitoque de até 10 dedos. Os botões de volume do celular controlam o volume do app.
- Ao sair do app (ou desconectar o fone) o som **para**, a gravação é fechada e os ajustes são salvos.
  Não toca em segundo plano.
- Gravações ficam no app; use **SHARE** para salvar em *Música/INTONARUMORI* ou enviar para outro app.

Requer **Android 10 ou mais novo**. Sem permissões especiais.

## Como gerar o APK (sem instalar nada no PC)

1. Crie uma conta em https://github.com (grátis).
2. Clique em **+ → New repository**. Dê um nome (ex.: `intonarumori-android`), deixe **Public** e clique em **Create repository**.
3. Descompacte o zip do projeto no computador.
4. No repositório novo, clique em **uploading an existing file** e arraste **o conteúdo** da pasta
   `intonarumori-android` (as pastas `android`, `core`, `host`, `.github` e os arquivos soltos).
   Clique em **Commit changes**.
   - A pasta `.github` começa com ponto e pode ficar **escondida** no seu computador. Se ela não aparecer para arrastar:
     no GitHub, **Add file → Create new file**, digite `.github/workflows/build.yml` como nome
     (as barras criam as pastas) e cole o conteúdo do arquivo `build.yml` do zip.
   - O envio pelo navegador aceita até 100 arquivos por vez. O projeto tem menos que isso.
5. Abra a aba **Actions**. O trabalho **Build APK** começa sozinho (leva uns 5 a 10 minutos na primeira vez).
6. Quando terminar (bolinha verde), clique nele e, no fim da página, em **Artifacts**, baixe **INTONARUMORI-apk**.
   Descompacte: dentro está `INTONARUMORI-mobile.apk`.
7. Se aparecer um **X vermelho**, clique no passo que falhou, copie o texto do erro e mande para quem está ajudando você.

Para refazer o APK depois: aba **Actions → Build APK → Run workflow**.

### Instalar no celular

1. Passe o `.apk` para o celular (cabo, Drive, Telegram...).
2. Toque no arquivo. O Android vai pedir para permitir **instalar apps desconhecidos** da origem que você usou
   (Arquivos, Drive, Chrome...). Permita só para essa origem.
3. Instale e abra **INTONARUMORI**.

Versões novas instalam **por cima** e mantêm suas gravações, desde que continuem assinadas com a mesma chave
(`android/app/pessoal.keystore`, senha `intonarumori`). **Não troque essa chave.**
Se aparecer "App não instalado" ao atualizar, é sinal de chave diferente: desinstale a antiga (perde as gravações; exporte antes).

### Publicar uma versão para baixar (opcional)

Na página do repositório: **Releases → Create a new release**, crie uma *tag* `v1.1` (sempre com `v` na frente) e publique.
O workflow anexa o APK nessa release automaticamente e usa a tag como **versão do app** (`v1.1` vira versão 1.1).
Sem tag, a versão sai como `1.0-buildN`. O código interno da versão (`versionCode`) é o número da execução, e sempre cresce,
então o Android aceita instalar por cima.

### Chave de assinatura própria (opcional, para quem for distribuir)

Por padrão o app é assinado com `android/app/pessoal.keystore` (pública, só para uso pessoal). Se um dia quiser uma chave **secreta**:

1. No seu computador (precisa do Java): `keytool -genkeypair -v -keystore minha.keystore -alias intonarumori -keyalg RSA -keysize 2048 -validity 10000`
2. Converta para texto: `base64 -w0 minha.keystore` (no Mac: `base64 -i minha.keystore`).
3. No GitHub: **Settings → Secrets and variables → Actions → New repository secret**. Crie `KEYSTORE_BASE64` (o texto do passo 2),
   `KEYSTORE_PASSWORD`, `KEY_ALIAS` e `KEY_PASSWORD`.
4. Guarde `minha.keystore` e as senhas em lugar seguro (backup!). Sem ela você nunca mais atualiza o app.

**Atenção:** trocar de chave **depois** de já ter instalado o app obriga a desinstalar a versão antiga (as gravações do app se perdem).
Decida isso antes de distribuir. Sem os Secrets, nada muda: continua a chave pessoal.

### gradlew (opcional)

O projeto usa o Gradle 8.9 instalado pelo próprio workflow. Se preferir ter o `gradlew` no repositório, depois de um build
baixe o artefato **gradle-wrapper-opcional** (aba Actions) e envie o conteúdo para a pasta `android/` do repositório.
Quando o `android/gradlew` existir, o workflow passa a usá-lo sozinho.

## Testes no PC (opcional, para quem programa)

```
make host                  # compila core/ + testes com ASAN/UBSAN; deve terminar em "TUDO OK"
sh host/android-check/run.sh   # Java + ponte JNI contra classes imitadas (precisa de JDK 17 e python3)
```

O ícone é gerado com o próprio código de desenho do app (`host/make_icon.c` + `host/make_icon.py`): sigilo ASMODEUS em VFD sobre um fundo de espectro de ruído.

## Estrutura

- `core/` — todo o motor e a interface, em C, sem dependências (som, 30 demônios, UI desenhada em software).
- `android/` — casca fina: Activity, AudioTrack, JNI, gravação em MediaStore. Sem AndroidX.
- `host/` — testes para rodar no PC.
- `HANDOFF.md` — histórico de decisões e estado do projeto (leia antes de mexer).

## Licença e chave de assinatura

GPL-3.0 (o gerador de demônios vem do NOIZ DEMONS, GPL-3.0; `gfx`/`mathx` vêm do h1, MIT — `core/LICENSE-h1.txt`).
A chave `pessoal.keystore` está publicada no repositório de propósito: é uma chave de **uso pessoal**,
boa para sideload e **não serve para publicar em loja** (qualquer um poderia assinar como você).
