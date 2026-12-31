![Streets of Rage 4 Ultrawide + Unlock FPS: o título do mod em uma explosão no estilo de quadrinhos](assets/cover.jpg)

# Streets of Rage 4 Ultrawide + Unlock FPS

[English](README.md) | **Português**

Um mod que faz o Streets of Rage 4 preencher telas ultrawide (21:9, 32:9 e outras) e desenha uma imagem por atualização do monitor, na velocidade original do jogo.

## ⬇️ Download: escolha a sua versão

| Sua tela | Versão | Download |
| --- | --- | --- |
| **21:9, 32:9 ou mais larga** (2560x1080, 3440x1440, 5120x1440) | **Ultrawide + Unlock FPS** | **[Baixar FNA3D.dll](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/FNA3D.dll)** |
| **16:9** (1920x1080, 2560x1440, 3840x2160) | **Só Unlock FPS** | **[Baixar FNA3D.dll](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/fps-only/FNA3D.dll)** |

As duas são para a versão Steam no Windows e se instalam do mesmo jeito, em [4 passos](#instalar). Instale só uma: os dois arquivos têm o mesmo nome.

> **Estado da versão ultrawide (v11):** nova, e por enquanto só conferida em simulações fora do jogo. Uma versão anterior (v9) foi jogada em um PC real, com Windows, em 3440x1440 (21:9) e 240 Hz, e as fases rodaram a 240 FPS, na velocidade normal. Outros formatos, outras taxas de atualização, uma campanha completa, o modo online e o Linux/Steam Deck não foram testados no jogo real.
>
> **Estado da versão só FPS (v2):** só foi conferida em simulações, de 60 a 240 Hz. **Ainda não foi jogada no jogo real.** Ela usa o mesmo código de FPS da versão ultrawide.
>
> **Versões anteriores:** [ultrawide v9](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/previous/v9/FNA3D.dll) e [v8b](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/previous/FNA3D.dll), as duas jogadas no PC real acima, e [só FPS v1](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/previous/fps-only/FNA3D.dll).

### O que há de novo na v11 (ultrawide)

- **Barra de vida gigante corrigida:** nas fases, o próprio mod deixava o HUD grande demais em telas largas (o dobro em 32:9, cerca de um terço maior em 21:9) e empurrava a barra do chefe para fora da tela. Agora ele tem o tamanho original. A v10 não corrigia isso: o texto dela culpava, por engano, outras modificações do `SOR4.exe`.
- **Programa HUD Size:** escolha o tamanho e a posição do HUD com medidores ([como usar](#tamanho-do-hud)).

A versão só FPS não mudou (v2).

### O que chegou na v9 e na v2

- **Início seguro:** se o jogo fechar por erro duas vezes seguidas, o mod desliga uma parte dele na próxima vez ([detalhes](#início-seguro)).
- **Registro de erros:** o log tenta anotar por que o jogo fechou, para o problema poder ser encontrado.
- **Conferência da instalação:** uma mensagem em inglês explica o que fazer se o `FNA3D_orig.dll` estiver faltando ou for uma cópia antiga do mod.
- **Mais leve para o processador** enquanto espera a próxima imagem.

Um jogador relatou que o jogo fecha ao escolher **Story**. Isso não aconteceu no nosso PC de teste e a causa ainda não é conhecida, então esta versão pode não resolver. Se acontecer com você, [envie o log](#problemas-comuns).

## O que o mod faz

A versão só FPS inclui apenas a linha **Taxa de quadros** abaixo. Ela deixa a imagem, a área de luta, os menus e as cutscenes como no jogo original.

| | Jogo original | Com o mod |
| --- | --- | --- |
| **Fases** | Imagem 16:9 | A câmera abre para os lados e preenche a tela |
| **Área de luta** | Para nas bordas do 16:9 | Você anda até a borda real da tela, e os inimigos entram por ela |
| **Cenário que falta** | Não aparece em 16:9 | Os vazios depois do fim da fase são preenchidos com cenário nítido, atrás dos personagens |
| **Menus** | 16:9 | Os fundos cobrem a tela; textos e botões mantêm o tamanho |
| **Cutscenes** | 16:9 | O vídeo aparece inteiro, sem cortes, e alarga aos poucos em direção às laterais |
| **Taxa de quadros** | 60 FPS | Acompanha o monitor nas fases (144 Hz = 144 FPS); os menus ficam em 60 |

**A velocidade do jogo não muda.** Golpes e física continuam em 60 passos por segundo, como o jogo foi projetado. O mod desenha imagens extras entre esses passos, então personagens, inimigos, objetos e câmera se movem com mais suavidade.

**O que ele não faz:** não cria novos desenhos de animação, então as poses desenhadas à mão trocam no ritmo original. Ele nunca altera o `SOR4.exe`: todas as mudanças são feitas na memória, com o jogo aberto.

## Instalar

Você precisa da versão Steam no Windows.

1. **Feche o jogo e abra a pasta dele.** Na Steam, clique com o botão direito em Streets of Rage 4, escolha **Gerenciar > Explorar arquivos locais** e abra a pasta `x64`.
2. **Renomeie o arquivo do jogo** `FNA3D.dll` para `FNA3D_orig.dll`. Não apague: o mod precisa dele.
3. **Baixe o `FNA3D.dll` do mod** para [a sua tela](#%EF%B8%8F-download-escolha-a-sua-versão) e coloque na mesma pasta `x64`.
4. **Abra o jogo pela Steam** e escolha nas opções a resolução do seu monitor.

A pasta deve ficar assim:

```
Streets of Rage 4\x64\
  SOR4.exe          o jogo, sem alteração
  FNA3D.dll         o mod
  FNA3D_orig.dll    o arquivo do próprio jogo, renomeado (738 KB)
```

**Funcionou?** Depois de abrir o jogo uma vez, abra o log na pasta `x64`:

| Versão | Arquivo de log | Deve conter |
| --- | --- | --- |
| Ultrawide | `ultrawide.log` | `OK: ultrawide fix v11 applied` |
| Só FPS | `unlockfps.log` | `OK: unlock fps v2 (16:9) applied` |

Para passar de 60 FPS, o monitor precisa estar acima de 60 Hz no Windows: **Configurações > Sistema > Tela > Tela avançada**.

**Vai atualizar ou trocar de versão?** Feche o jogo e substitua só o `FNA3D.dll` do mod. Deixe o `FNA3D_orig.dll` como está.

## Opções

| O que você quer | Como fazer |
| --- | --- |
| Alternar entre 60 FPS e desbloqueado durante o jogo | Aperte **F8** |
| Ficar sempre em 60 FPS | Crie um arquivo vazio chamado `fps60.txt` em `x64` |
| Manter a área de luta original em 16:9 para jogar online (só na versão ultrawide) | Crie um arquivo vazio chamado `ultrawide_online.txt` em `x64` |

Reinicie o jogo depois de criar ou apagar um desses arquivos. O Windows pode esconder o final `.txt`, então confira se o nome não ficou `fps60.txt.txt`.

### Tamanho do HUD

Para a versão ultrawide, v11 ou mais nova.

1. **[Baixe o HUD-Size.exe](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/raw/main/download/HUD-Size.exe)** e coloque na pasta `x64`, junto do `FNA3D.dll` do mod.
2. Abra e mova os medidores. O **tamanho** vai de 50% a 200% (100% é o original). A **posição** vai de perto do centro (0%) até as bordas da tela (100%).
3. A mudança aparece na hora dentro da fase, mesmo com o jogo aberto: use Alt+Tab para trocar entre os dois.

Ele muda as barras de vida, o contador de golpes, a barra do chefe e outras partes do HUD nas fases. Os menus mantêm o tamanho. O programa só escreve o arquivo `hud_size.txt`; apague esse arquivo para voltar a 100%. Com dois ou mais jogadores, tamanhos grandes podem sobrepor as barras. O Windows pode mostrar um aviso, porque o programa não tem assinatura paga.

### Início seguro

O mod conta quantas vezes seguidas o jogo fechou por erro, no arquivo `mod_safe.txt` em `x64`:

| Erros seguidos | Versão ultrawide | Versão só FPS |
| --- | --- | --- |
| 2 | FPS alto desligado | Mod desligado |
| 4 | Preenchimento das laterais também desligado | Mod desligado |
| 6 | Mod desligado | Mod desligado |

Para ligar tudo de novo, feche o jogo e apague o `mod_safe.txt`. Alguns tipos de fechamento não podem ser detectados e não são contados.

### Jogar online

Na versão ultrawide, a área de luta maior pode dessincronizar a partida com quem não usa o mesmo mod e o mesmo formato de tela. Crie o `ultrawide_online.txt` antes de jogar online. A imagem continua ultrawide, e só os limites da jogabilidade voltam ao 16:9.

## Desinstalar

1. Feche o jogo.
2. Em `x64`, apague o `FNA3D.dll` do mod.
3. Renomeie o `FNA3D_orig.dll` de volta para `FNA3D.dll`.

Você também pode apagar o log e os arquivos `.txt` que criou.

## Problemas comuns

- **O jogo fecha sozinho (por exemplo, no Story):** [abra uma issue](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/issues) com o `ultrawide.log` ou o `unlockfps.log` da pasta `x64`, a sua resolução e taxa de atualização. Guarde o log antes de abrir o jogo de novo, porque cada início o substitui. Você também pode tentar a opção `fps60.txt`.
- **O FPS alto parou sozinho:** procure `SAFE START` no log e veja [Início seguro](#início-seguro).
- **O jogo não abre:** confira se `FNA3D.dll` e `FNA3D_orig.dll` estão os dois em `x64`. Se continuar falhando, desinstale o mod e [abra uma issue](https://github.com/Vevo999/Streets-of-Rage-4-Ultrawide-Unlock-FPS/issues).
- **O mod sumiu depois de uma atualização ou verificação de arquivos:** a Steam colocou o `FNA3D.dll` original de volta. Apague o `FNA3D_orig.dll` antigo e repita a instalação.
- **O log diz "unknown game version":** o seu jogo é de uma versão diferente daquela para a qual o mod foi feito. O mod se desliga e o jogo roda normalmente.
- **O log diz "renderer is not D3D11":** a imagem continua larga, mas as laterais vazias não são preenchidas.
- **O Windows ou o antivírus avisa sobre o arquivo:** a DLL não tem assinatura digital paga e altera o jogo na memória, e alguns antivírus desconfiam disso. O código completo está em [src](src), e as somas de verificação estão aqui: [ultrawide](download/SHA256SUMS.txt), [só FPS](download/fps-only/SHA256SUMS.txt).
- **A barra de vida e a interface estão enormes:** atualize para a v11 ou mais nova, ou escolha um tamanho menor com o [HUD Size](#tamanho-do-hud). Se continuar, envie o log e um print.
- **Algo ficou estranho:** abra uma issue com um print, a fase, a sua resolução e taxa de atualização, e o arquivo de log.

## Limites conhecidos

- Nas arenas pequenas, principalmente em 32:9, a área depois do fim da fase não tem chão, então não dá para andar nela.
- Onde falta muito cenário, pode aparecer alguma repetição.
- Nas cutscenes, o que está perto das laterais parece mais largo, até cerca do dobro bem na ponta em 21:9. Em 32:9, as pontas são completadas com um reflexo escurecido.
- A suavização pode atrasar a imagem em cerca de 2 centésimos de segundo.

## Para desenvolvedores

Quem só quer jogar não precisa desta parte. A DLL entra no lugar da biblioteca gráfica do jogo, repassa as chamadas ao `FNA3D_orig.dll` e altera o código do jogo na memória. Antes disso ela confere os bytes esperados e, se forem diferentes, não muda nada.

Compile com o mingw-w64 executando `src/build.sh` (ultrawide) ou `src/fps-only/build.sh` (só FPS).

- `src/uw.c`: carregamento, conferência da versão e alterações.
- `src/hooks.c`: câmera e limites da jogabilidade.
- `src/fill.c`: preenchimento das laterais, menus e cutscenes (Direct3D 11).
- `src/fps.c`: ritmo dos quadros e suavização do movimento.
- `src/crash.c`: proteção contra erros e registro deles.
- `src/hud-size`: o programa HUD Size.
- `src/fps-only`: o código da versão só FPS.

## Créditos

Streets of Rage 4 foi criado por Dotemu, Lizardcube e Guard Crush Games. Streets of Rage é uma série da SEGA. Todos os direitos pertencem aos seus donos. Este é um mod de fã, não oficial, sem vínculo com eles nem aprovação deles, e você precisa ter o jogo. O repositório não contém arquivos do jogo, e a capa é uma arte original feita para o mod.
