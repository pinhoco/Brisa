// Testes das regras do Regras.swift. Rodar com ./testar.sh (macOS ou Linux, só precisa do Swift).
import Foundation

var falhas = 0
func confere<T: Equatable>(_ obtido: T, _ esperado: T, _ caso: String, linha: Int = #line) {
  if obtido != esperado { falhas += 1; print("FALHOU (linha \(linha)) \(caso): veio \(obtido), esperava \(esperado)") }
}
let u = { (s: String) in URL(string: s)! }

// hosts
confere(hostDeDentro("www.youtube.com"), true, "subdomínio do YouTube")
confere(hostDeDentro("YOUTUBE.COM"), true, "maiúsculas")
confere(hostDeDentro("i.ytimg.com"), true, "imagens")
confere(hostDeDentro("outroyoutube.com"), false, "domínio que só termina igual")
confere(hostDeDentro(nil), false, "sem host")
confere(ehYouTube("m.youtube.com"), true, "m.youtube.com")
confere(ehYouTube("accounts.google.com"), false, "Google não é YouTube")

// links
confere(destino(de: u("https://www.youtube.com/watch?v=abc")), .deixar, "vídeo fica no app")
confere(destino(de: u("about:blank")), .deixar, "about:")
confere(destino(de: u("https://exemplo.com.br/x")), .abrirFora(u("https://exemplo.com.br/x")), "site de fora")
confere(destino(de: u("https://www.youtube.com/redirect?q=https%3A%2F%2Fexemplo.com")), .abrirFora(u("https://exemplo.com")), "redirect pra site")
confere(destino(de: u("https://www.youtube.com/redirect?q=file%3A%2F%2F%2FApplications%2FCalculator.app")), .ignorar, "redirect pra arquivo do Mac")
confere(destino(de: u("https://www.youtube.com/redirect?q=zoommtg%3A%2F%2Fx")), .ignorar, "redirect pra esquema de outro app")
confere(destino(de: u("https://www.youtube.com/shorts/dQw4w9WgXcQ")), .trocarPor(u("https://www.youtube.com/watch?v=dQw4w9WgXcQ")), "Short vira vídeo")
confere(destino(de: u("https://www.youtube.com/shorts/a%20b")), .trocarPor(INICIO), "Short com id inválido")
confere(destinoDeJanelaNova(u("https://www.youtube.com/watch?v=x")), .trocarPor(u("https://www.youtube.com/watch?v=x")), "janela nova do YouTube")
confere(destinoDeJanelaNova(u("https://exemplo.com")), .abrirFora(u("https://exemplo.com")), "janela nova de fora")
confere(destinoDeJanelaNova(u("file:///etc/passwd")), .ignorar, "janela nova pra arquivo")
confere(podeAbrirFora(u("mailto:a@b.com")), true, "mailto")

// busca
confere(enderecoDeBusca("  ")?.absoluteString, nil, "busca vazia")
confere(enderecoDeBusca("gato")?.absoluteString, SITE + "/results?search_query=gato", "busca simples")
confere(enderecoDeBusca("a&b+c=d#e;f ção")?.absoluteString, SITE + "/results?search_query=a%26b%2Bc%3Dd%23e%3Bf%20%C3%A7%C3%A3o", "caracteres que cortariam a busca")

// caminhos e abas
confere(caminhoDe(u("https://www.youtube.com/playlist?list=WL")), "/playlist?list=WL", "caminho com busca")
confere(caminhoDe(u("https://www.youtube.com/")), "/", "raiz")
confere(caminhoDe(nil), nil, "sem página")
confere(secoesVisiveis(ocultas: []).count, SECOES.count, "nada oculto")
confere(secoesVisiveis(ocultas: [ABA_INICIAL, "/"]).map { $0.caminho }.contains(ABA_INICIAL), true, "Inscrições não some")
confere(secoesVisiveis(ocultas: ["/"]).map { $0.caminho }.contains("/"), false, "Indicações some")
let todas = secoesVisiveis(ocultas: [])
confere(PreCarregamento.desligado.abas(visiveis: todas), [ABA_INICIAL], "pré-carregamento desligado")
confere(PreCarregamento.todas.abas(visiveis: todas).count, SECOES.count, "todas as abas")
confere(PreCarregamento.principais.abas(visiveis: todas), SECOES.prefix(4).map { $0.caminho }, "principais")
confere(PreCarregamento.principais.abas(visiveis: secoesVisiveis(ocultas: ["/feed/history"])).count, 3, "principais sem a oculta")
confere(PreCarregamento.principais.nome, "Principais (Inscrições, Assistir mais tarde, Indicações e Histórico)", "nome no menu")

// grade e zoom
confere(colunasDaGrade(largura: 300), 1, "janela estreita")
confere(colunasDaGrade(largura: 1440), 3, "janela comum")
confere(colunasDaGrade(largura: 5000), 6, "no máximo 6")
confere(zoomValido(0.1), 0.5, "zoom mínimo")
confere(zoomValido(3), 2.0, "zoom máximo")
confere(zoomValido(1.1500001), 1.2, "zoom de 10 em 10")

// ajustes: valores padrão e chaves de sempre
let d = UserDefaults(suiteName: "brisa-testes")!
d.removePersistentDomain(forName: "brisa-testes")
let a = Ajustes(d: d)
confere(a.preCarregar, .desligado, "pré-carregamento padrão")
confere(a.zoom, 1, "zoom padrão")
d.set("todas", forKey: "preCarregar")
confere(a.preCarregar, .todas, "lê a chave antiga")
d.set("lixo", forKey: "preCarregar")
confere(a.preCarregar, .desligado, "valor desconhecido")
a.fotoConta = Data([1, 2])
confere(a.fotoConta, Data([1, 2]), "guarda a foto")
a.fotoConta = nil
confere(d.object(forKey: "fotoConta") == nil, true, "apaga a foto")
d.removePersistentDomain(forName: "brisa-testes")

if falhas > 0 { print("\(falhas) teste(s) falharam"); exit(1) }
print("Todos os testes passaram")
