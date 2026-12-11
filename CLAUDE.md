# Pulse — instruções para o Claude Code

Pulse é um fork pessoal do HallJoy (PashOK7/HallJoy, AGPL-3.0) mantido por
italomarlon. O dono deste repositório é o italomarlon: as decisões dele valem
sobre as regras herdadas em `AGENTS.md` e `docs/`.

## Regras do Pulse (prevalecem sobre AGENTS.md)

- **Design pode e deve mudar.** A regra herdada "Preserve the original HallJoy
  design" NÃO vale aqui. O alvo é o design do canvas:
  https://claude.ai/code/artifact/1343175c-3175-4527-8604-f55344ba0aad
  (telas: Mapear teclas, Configuração/Curva, Teste do controle, Perfis, Mouse,
  Ajustes). Estilo: minimalista moderno, roxo "Vice City" (roxo #8B5CF6,
  rosa #F0479A, laranja #FF8A3D, fundo #0B0812, painel #110D19).
- **Nada de HallJoy na interface**, exceto os créditos: rodapé do menu lateral
  ("Based on HallJoy by PashOK7 (AGPL-3.0)"), diálogo de licenças e README.
  Não use Discord do HallJoy; links de suporte vão para
  https://github.com/italomarlon/Pulse/issues. O log é `Pulse.log`.
- Manter LICENSE (AGPL-3.0) e os créditos. Não apagar funções existentes ao
  redesenhar: reorganizar, não remover.
- Regras herdadas sobre Google Sheet, release.py, tester delivery e
  publicação do HallJoy não se aplicam ao Pulse.
- Responda ao usuário em português.

## Build e testes

- Build local (Windows): `BUILD.cmd` usa `tools/build.ps1`, que tem guardas
  antigas quebradas. Use as flags da build Rust (as mesmas do CI):
  `MSBuild src\HallJoyProject\HallJoy\HallJoy.vcxproj /m /p:Configuration=Release /p:Platform=x64 /p:HallJoyRustMapping=true /p:HallJoyMad68ProRNative=true /p:HallJoyKeychronOnboardExperimental=true /p:HallJoyAttackSharkR85Diagnostic=false /p:HallJoyAttackSharkProDiagnostic=false /p:HallJoyAjazzDiagnostic=false /p:HallJoyInputPathDiagnostic=false`
  (veja `.github/workflows/native-backend-checks.yml`, job `windows-release`).
- Antes de commitar: `python tools/run_native_backend_checks.py --static-only`
  (auditorias) e, se possível, o runner completo.
- Autotestes da imagem: `HallJoy.exe --halljoy-rust-mapping-self-test` e
  `--halljoy-test-rust-ui` (este retorna 100+índice do teste que falhou).
- O executável interno ainda se chama HallJoy.exe; o CI copia para Pulse.exe.
- Desenho com dois caminhos (C++ legado e Rust): ao mudar cores/forma de
  controles, mude os dois igual (`custom_page_controls.cpp` e
  `src/HallJoyRust/src/page_controls.rs`, `tab_dark.h` e
  `windows_tab_strip.rs`), senão `--halljoy-test-rust-ui` falha.
- Cuidado com macros do Windows (`small`, `min`, `max`) em nomes de variável.

## Já feito

- Nome Pulse, ícone novo, dados em %LOCALAPPDATA%\Pulse, crédito AGPL.
- Paleta roxa (ui_theme.cpp + remapeamento de cores), profundidade em degradê
  como barrinha na base da tecla, teclas arredondadas, teclas mapeadas roxas.
- Menu lateral (`sidebar_nav.h`) com cartão Ativo/Pausar; abas viraram título.
- Interruptores no lugar das caixinhas; aviso "sem teclado" roxo.
- Opção "Mouse buttons to controller" (aba Mouse): botões do mouse mapeados vão
  só para o controle virtual (Rocket League vê um único controle).

## Falta (em ordem)

1. Mapear teclas: cabeçalho com perfil + "Salvar perfil"; teclado em cartão com
   selo "N teclas mapeadas"; nome do comando na tecla; painel da tecla à
   direita (profundidade, ativação, zona morta, curva); comandos em chips.
2. Português (nova coluna em `ui_translations.inc` + idioma em `ui_language.h`).
3. Configuração/Curva no estilo do canvas (curva em degradê, cartões à direita;
   manter Mode, button threshold, Snap Stick, Last Key Priority, Block Bound Keys
   num cartão "Comportamento").
4. Teste do controle, Perfis, Mouse e Ajustes como no canvas.
5. Bug: às vezes aparecem dois controles virtuais e só reiniciar o PC resolve.
   Pedir o `Pulse.log` ao usuário; ver `vigem_child_transport.cpp`,
   `vigem_output_process_*`, `process_generation_supervisor.cpp`. Depois criar
   o botão "Reparar controles" nos Ajustes.
6. Testar com o teclado analógico e o mouse HyperX Pulsefire Haste 2 no
   Rocket League.
