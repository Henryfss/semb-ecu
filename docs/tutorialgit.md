# Como editar o projeto e enviar para o GitHub

Guia para quem vai trabalhar no projeto pelo próprio PC com Windows.
Repositório: <https://github.com/Henryfss/semb-ecu>

## Parte 1: preparar o PC (só uma vez)

### 1. Aceite o convite

Crie uma conta em <https://github.com> e passe o seu nome de usuário ao Henry. O convite chega por e-mail e também aparece em <https://github.com/Henryfss/semb-ecu/invitations>. Sem aceitar, o repositório aparece como "404", porque é privado.

> **Henry:** no repositório, abra *Settings → Collaborators → Add people* e informe o usuário do colega.

### 2. Instale os programas

- **Git:** <https://git-scm.com/download/win> (pode deixar todas as opções padrão)
- **VS Code**, para editar: <https://code.visualstudio.com>

### 3. Diga ao Git quem você é

Abra o **Git Bash** pelo menu Iniciar e rode, com os seus dados. O e-mail deve ser o mesmo da conta do GitHub, para os commits aparecerem no seu perfil:

```bash
git config --global user.name "Seu Nome"
git config --global user.email "seu-email@exemplo.com"
git config --global core.autocrlf input
```

A última linha evita que o Windows troque o fim de linha dos arquivos.

### 4. Baixe o projeto

```bash
cd ~/Documents
git clone https://github.com/Henryfss/semb-ecu.git
cd semb-ecu
code .
```

Na primeira vez, abre uma janela do navegador para entrar no GitHub. O `code .` abre o projeto no VS Code. Se ele não for reconhecido, abra o VS Code e use *Arquivo → Abrir Pasta*.

**Clone só uma vez.** Depois, use sempre a mesma pasta.

## Parte 2: rotina de trabalho (sempre)

No VS Code, abra um terminal em *Terminal → Novo Terminal*. Ele já começa na pasta do projeto.

**1. Atualize antes de começar:**

```bash
git pull
```

**2. Edite os arquivos e salve** (Ctrl+S).

**3. Veja o que mudou:**

```bash
git status
git diff
```

Em vermelho fica o que ainda não foi escolhido para o commit. Se o `git diff` ocupar a tela toda, saia com a tecla `q`.

**4. Escolha os arquivos e faça o commit:**

```bash
git add docs/mapa-can.md
git commit -m "docs: atualiza os IDs do Sevcon"
```

**5. Envie ao GitHub:**

```bash
git push
```

O `commit` salva só no seu PC. É o `push` que faz aparecer no GitHub.

## Enviar uma parte nova do projeto

Para incluir uma pasta que recebeu de alguém, como `firmware/sniffer-esp32`:

1. Rode `git pull`.
2. Copie a pasta para o mesmo lugar dentro de `semb-ecu`. Não copie nenhuma pasta `.git`, `.pio` ou `build`.
3. Leia e teste o que está enviando: o commit sai com o seu nome, e você pode ter que explicá-lo.
4. Envie:

```bash
git add firmware/sniffer-esp32
git status
git commit -m "sniffer: leitura do CAN do Sevcon"
git push
```

Se o trabalho foi feito com outra pessoa, dê o crédito a ela. Use um segundo `-m` no commit:

```bash
git commit -m "sniffer: leitura do CAN do Sevcon" -m "Co-authored-by: Nome <email-do-github@exemplo.com>"
```

## Mensagens de commit

Formato: `parte: o que mudou`. Um commit para cada assunto.

| Bom | Ruim |
|---|---|
| `ecu: corrige validade do heartbeat` | `alterações` |
| `docs: adiciona ligação do transceptor` | `aaa` |

## Combinados da equipe

- **Avise no grupo qual arquivo vai editar.** Duas pessoas no mesmo trecho geram conflito.
- **Commits pequenos e `push` frequente.**
- **Não envie** senhas nem arquivos compilados (`.bin`, `.elf`, `build/`).
- **Nunca use `git push --force`:** ele pode apagar o trabalho dos outros.

## Se algo der errado

| Mensagem ou problema | O que fazer |
|---|---|
| `rejected` no `git push` | Há algo novo no GitHub: `git pull` e depois `git push` |
| `Need to specify how to reconcile divergent branches` | `git pull --no-rebase` e depois `git push` |
| Abriu um editor pedindo mensagem de "merge" | No Vim, digite `:wq` e Enter |
| `Repository not found` ou erro 403 | Convite não aceito, ou login em outra conta |
| Adicionei o arquivo errado, sem commit | `git restore --staged caminho/do/arquivo` |
| Quero descartar o que editei num arquivo | `git restore caminho/do/arquivo` (**não tem volta**) |

### Conflito

Aparece `CONFLICT` quando duas pessoas mudaram o mesmo trecho. No arquivo fica assim:

```
<<<<<<< HEAD
minha versão
=======
versão do colega
>>>>>>> ...
```

1. No VS Code, escolha *Accept Current* (a sua), *Accept Incoming* (a do colega) ou *Accept Both*.
2. Confira que não sobrou nenhuma marca `<<<<`, `====` ou `>>>>` e salve.
3. Conclua:

```bash
git add caminho/do/arquivo
git commit -m "resolve conflito em arquivo"
git push
```

Na dúvida, rode `git merge --abort` para voltar ao estado anterior e peça ajuda.

## Compilar (opcional)

Para editar textos e código, o que está acima basta. Para compilar a ECU, use o WSL com as ferramentas do lab-13; os comandos estão em [`firmware/ecu/README.md`](../firmware/ecu/README.md).

No WSL, faça outro `git clone` dentro dele e entre no GitHub com `gh auth login`.
