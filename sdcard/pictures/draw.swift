import AppKit
// usage: draw <out.png> <title> <line> [<line> ...] ; white text on transparent, 800x480
let a = CommandLine.arguments
let out = a[1], title = a[2], lines = Array(a[3...])
let W = 800, H = 480
let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: W, pixelsHigh: H, bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
rep.size = NSSize(width: W, height: H)
NSGraphicsContext.saveGraphicsState()
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
// PREVIEW_BG=r,g,b fills the background (for looking at it on a computer only; the radio pictures stay transparent)
if let bg = ProcessInfo.processInfo.environment["PREVIEW_BG"] { let c = bg.split(separator: ",").map { CGFloat(Double($0)!) / 255 }; NSColor(red: c[0], green: c[1], blue: c[2], alpha: 1).setFill(); NSRect(x: 0, y: 0, width: W, height: H).fill() }
let ps = NSMutableParagraphStyle(); ps.alignment = .center
func draw(_ s: String, _ size: CGFloat, _ bold: Bool, _ y: CGFloat) {
  let f = bold ? NSFont.boldSystemFont(ofSize: size) : NSFont.systemFont(ofSize: size)
  let at: [NSAttributedString.Key: Any] = [.font: f, .foregroundColor: NSColor.white, .paragraphStyle: ps]
  (s as NSString).draw(in: NSRect(x: 20, y: y, width: CGFloat(W - 40), height: size * 1.4), withAttributes: at)
}
draw(title, 44, true, 360)
var y: CGFloat = 280
for l in lines { draw(l, 27, false, y); y -= 46 }
NSGraphicsContext.restoreGraphicsState()
try! rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: out))
