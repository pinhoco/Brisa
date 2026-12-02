// Regras do app que não dependem de janela nem de WebKit: endereços, abas, ajustes salvos e a
// decisão de onde cada link abre. Só usa Foundation, então compila e roda os testes em qualquer
// sistema (./testar.sh), inclusive Linux.
import Foundation

let SITE = "https://www.youtube.com"
let ABA_INICIAL = "/feed/subscriptions"
let INICIO = URL(string: SITE + ABA_INICIAL)!
// Agente de Safari: o Google recusa login em navegador que ele não reconhece
let AGENTE = "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/26.0 Safari/605.1.15"

struct Secao { let nome: String; let simbolo: String; let caminho: String }
let SECOES: [Secao] = [
  Secao(nome: "Inscrições", simbolo: "play.square.stack", caminho: ABA_INICIAL),
  Secao(nome: "Assistir mais tarde", simbolo: "clock", caminho: "/playlist?list=WL"),
  Secao(nome: "Indicações", simbolo: "sparkles", caminho: "/"),
  Secao(nome: "Histórico", simbolo: "clock.arrow.circlepath", caminho: "/feed/history"),
  Secao(nome: "Playlists", simbolo: "list.bullet.rectangle", caminho: "/feed/playlists"),
  Secao(nome: "Canais", simbolo: "person.2", caminho: "/feed/channels"),
]

// ---------- onde cada link abre ----------
// hosts que abrem dentro do app; o resto vai pro navegador padrão
func hostDeDentro(_ host: String?) -> Bool {
  guard let h = host?.lowercased() else { return false }
  let dentro = ["youtube.com", "google.com", "google.com.br", "gstatic.com", "googleusercontent.com",
                "youtube-nocookie.com", "ytimg.com", "googlevideo.com", "gg.google.com"]
  return dentro.contains { h == $0 || h.hasSuffix("." + $0) }
}

func ehYouTube(_ host: String?) -> Bool {
  guard let h = host?.lowercased() else { return false }
  return h == "youtube.com" || h.hasSuffix(".youtube.com")
}

// o endereço vem de link de página (descrição, comentário), então só passa o que é da web:
// file:, esquema de outro app e afins abririam arquivo ou app do Mac sem perguntar nada
func podeAbrirFora(_ u: URL) -> Bool {
  guard let s = u.scheme?.lowercased() else { return false }
  return ["http", "https", "mailto"].contains(s)
}

enum Destino: Equatable {
  case deixar              // a página segue normalmente
  case abrirFora(URL)      // vai pro navegador padrão
  case trocarPor(URL)      // cancela e carrega este endereço na mesma página
  case ignorar             // cancela e não faz nada
}

// navegação do quadro principal da página
func destino(de u: URL) -> Destino {
  if ["about", "blob", "data"].contains(u.scheme ?? "") { return .deixar }
  // link de fora que passa pelo /redirect do YouTube: abre o destino direto no navegador
  if hostDeDentro(u.host), u.path == "/redirect",
     let q = URLComponents(url: u, resolvingAgainstBaseURL: false)?.queryItems?.first(where: { $0.name == "q" })?.value,
     let fora = URL(string: q) {
    return podeAbrirFora(fora) ? .abrirFora(fora) : .ignorar
  }
  // Shorts abre como vídeo normal
  if hostDeDentro(u.host), u.path.hasPrefix("/shorts/") {
    let id = u.path.dropFirst("/shorts/".count).split(separator: "/").first.map(String.init) ?? ""
    return .trocarPor(enderecoDoVideo(id) ?? INICIO)
  }
  if !hostDeDentro(u.host), u.scheme == "http" || u.scheme == "https" { return .abrirFora(u) }
  return .deixar
}

// janela nova (target=_blank): YouTube e Google ficam no app, o resto vai pro navegador
func destinoDeJanelaNova(_ u: URL) -> Destino {
  if hostDeDentro(u.host) { return .trocarPor(u) }
  return podeAbrirFora(u) ? .abrirFora(u) : .ignorar
}

// id de vídeo do YouTube: letras, números, - e _. Com caractere inválido, URL(string:) devolve nil no macOS 13.
func enderecoDoVideo(_ id: String) -> URL? {
  let valido = !id.isEmpty && id.allSatisfy { $0.isASCII && ($0.isLetter || $0.isNumber || $0 == "-" || $0 == "_") }
  return valido ? URL(string: SITE + "/watch?v=" + id) : nil
}

func enderecoDeBusca(_ texto: String) -> URL? {
  let t = texto.trimmingCharacters(in: .whitespacesAndNewlines)
  guard !t.isEmpty else { return nil }
  // sem estes, o texto escaparia do parâmetro (& e # cortam, + vira espaço, = e ; confundem leitores)
  var permitidos = CharacterSet.urlQueryAllowed
  permitidos.remove(charactersIn: "&+=#;")
  guard let q = t.addingPercentEncoding(withAllowedCharacters: permitidos) else { return nil }
  return URL(string: SITE + "/results?search_query=" + q)
}

// caminho + busca, no formato das chaves de SECOES ("/playlist?list=WL")
func caminhoDe(_ u: URL?) -> String? {
  guard let u = u else { return nil }
  return u.path + (u.query.map { "?" + $0 } ?? "")
}

// ---------- abas ----------
enum PreCarregamento: String, CaseIterable {
  case desligado, principais, todas

  var nome: String {
    switch self {
    case .desligado: return "Desligado (carrega ao clicar)"
    case .principais:
      let nomes = PreCarregamento.abasPrincipais.map { $0.nome }
      return "Principais (" + nomes.dropLast().joined(separator: ", ") + " e " + nomes.last! + ")"
    case .todas: return "Todas as abas"
    }
  }
  static var abasPrincipais: ArraySlice<Secao> { SECOES.prefix(4) }

  // Desligado: só a aba inicial. Principais: as 4 primeiras abas. Todas: todas as abas visíveis.
  func abas(visiveis: [Secao]) -> [String] {
    let caminhos = visiveis.map { $0.caminho }
    switch self {
    case .todas: return caminhos
    case .desligado: return [ABA_INICIAL]
    case .principais:
      let principais = Set(PreCarregamento.abasPrincipais.map { $0.caminho })
      return caminhos.filter { principais.contains($0) }
    }
  }
}

// Inscrições fica sempre na barra
func secoesVisiveis(ocultas: [String]) -> [Secao] {
  SECOES.filter { $0.caminho == ABA_INICIAL || !ocultas.contains($0.caminho) }
}

// colunas da grade pela largura: cartão de pelo menos 380 px, 40 px de vão, 56 px de margem de cada lado,
// de 1 a 6 colunas. A largura é em px da página (já descontado o zoom).
func colunasDaGrade(largura: Double) -> Int {
  min(6, max(1, Int((largura - 112 + 40) / (380 + 40))))
}

// zoom da interface entre 50% e 200%, de 10 em 10
func zoomValido(_ z: Double) -> Double {
  (min(2.0, max(0.5, z)) * 10).rounded() / 10
}

// ---------- ajustes salvos ----------
// as chaves ficam num lugar só; os nomes são os de sempre, então o que já está salvo continua valendo
struct Ajustes {
  var d: UserDefaults = .standard

  var temaClaro: Bool {
    get { d.bool(forKey: "temaClaro") }
    nonmutating set { d.set(newValue, forKey: "temaClaro") }
  }
  var semRecomendacoes: Bool {
    get { d.bool(forKey: "semRecomendacoes") }
    nonmutating set { d.set(newValue, forKey: "semRecomendacoes") }
  }
  var zoom: Double {
    get { let z = d.double(forKey: "zoom"); return z > 0 ? z : 1 }
    nonmutating set { d.set(newValue, forKey: "zoom") }
  }
  var preCarregar: PreCarregamento {
    get { d.string(forKey: "preCarregar").flatMap(PreCarregamento.init(rawValue:)) ?? .desligado }
    nonmutating set { d.set(newValue.rawValue, forKey: "preCarregar") }
  }
  var abasOcultas: [String] {
    get { d.stringArray(forKey: "abasOcultas") ?? [] }
    nonmutating set { d.set(newValue, forKey: "abasOcultas") }
  }
  var fotoConta: Data? {
    get { d.data(forKey: "fotoConta") }
    nonmutating set { if let v = newValue { d.set(v, forKey: "fotoConta") } else { d.removeObject(forKey: "fotoConta") } }
  }
}
let ajustes = Ajustes()
