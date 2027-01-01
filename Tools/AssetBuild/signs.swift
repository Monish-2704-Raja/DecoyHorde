import Foundation
import CoreGraphics
import CoreText
let root = CommandLine.arguments[1]
let fonts = "/Users/Shared/Epic Games/UE_5.9/Engine/Content/Slate/Fonts/"
func font(_ n:String,_ s:CGFloat)->CTFont { let d = CTFontManagerCreateFontDescriptorsFromURL(URL(fileURLWithPath: fonts+n) as CFURL) as! [CTFontDescriptor]; return CTFontCreateWithFontDescriptor(d[0], s, nil) }
let W=2048,H=2048
let cs = CGColorSpace(name: CGColorSpace.sRGB)!
let c = CGContext(data:nil,width:W,height:H,bitsPerComponent:8,bytesPerRow:W*4,space:cs,bitmapInfo:CGImageAlphaInfo.premultipliedFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)!
func col(_ r:CGFloat,_ g:CGFloat,_ b:CGFloat,_ a:CGFloat=1)->CGColor { CGColor(srgbRed:r,green:g,blue:b,alpha:a) }
c.setFillColor(col(0,0,0)); c.fill(CGRect(x:0,y:0,width:W,height:H))
// draws text fitted into a rect (top-left coords)
func text(_ s:String,_ r:CGRect,_ k:CGColor,_ f:String="Roboto-Bold.ttf",track:CGFloat=0) {
  var size:CGFloat = r.height*0.95
  func line(_ z:CGFloat)->CTLine { CTLineCreateWithAttributedString(NSAttributedString(string:s,attributes:[NSAttributedString.Key(kCTFontAttributeName as String):font(f,z),NSAttributedString.Key(kCTForegroundColorAttributeName as String):k,NSAttributedString.Key(kCTKernAttributeName as String):track*z])) }
  var b = CTLineGetBoundsWithOptions(line(size),.useGlyphPathBounds)
  let k2 = min(r.width/b.width, r.height/b.height); size *= k2; let l=line(size); b=CTLineGetBoundsWithOptions(l,.useGlyphPathBounds)
  c.textPosition = CGPoint(x:r.midX-b.width/2-b.minX, y:CGFloat(H)-r.midY-b.height/2-b.minY); CTLineDraw(l,c)
}
func rect(_ r:CGRect,_ k:CGColor){ c.setFillColor(k); c.fill(CGRect(x:r.minX,y:CGFloat(H)-r.maxY,width:r.width,height:r.height)) }
func frame(_ r:CGRect,_ k:CGColor,_ w:CGFloat){ c.setStrokeColor(k); c.setLineWidth(w); c.stroke(CGRect(x:r.minX,y:CGFloat(H)-r.maxY,width:r.width,height:r.height)) }
func R(_ x:Int,_ y:Int,_ w:Int,_ h:Int)->CGRect{ CGRect(x:x,y:y,width:w,height:h) }
// 6 strips 2048x192
let strips:[(String,CGColor,CGColor)] = [
 ("HOLLIS & DAUGHTER  ARMS · TACKLE",col(0.05,0.06,0.05),col(1,0.72,0.32)),
 ("HOTEL VESPER",col(0.06,0.01,0.02),col(1,0.16,0.12)),
 ("KESTREL PHARMACY",col(0.0,0.05,0.04),col(0.25,1,0.62)),
 ("LANTERN STREET LAUNDRY",col(0.02,0.04,0.08),col(0.5,0.78,1)),
 ("BRINE & OAK  PUBLIC HOUSE",col(0.07,0.05,0.02),col(0.93,0.8,0.5)),
 ("DISTRICT 7  EVACUATION GATE",col(0.75,0.55,0.05),col(0.05,0.04,0.02))]
for (i,s) in strips.enumerated(){ let r=R(0,i*192,2048,192); rect(r,s.1); frame(r.insetBy(dx:14,dy:14),s.2.copy(alpha:0.55)!,5); text(s.0,r.insetBy(dx:90,dy:48),s.2,track:0.06) }
// posters 512x896 at y=1152
let py=1152
func poster(_ i:Int,_ bg:CGColor,_ f:()->Void){ rect(R(i*512,py,512,896),bg); f() }
poster(0,col(0.72,0.66,0.52)){ rect(R(20,py+20,472,150),col(0.5,0.07,0.05)); text("CURFEW",R(50,py+55,412,80),col(0.85,0.8,0.66)); text("DUSK TO DAWN",R(50,py+210,412,48),col(0.1,0.09,0.08)); for k in 0..<7 { rect(R(60,py+300+k*44,[390,360,380,300,385,340,210][k],14),col(0.2,0.18,0.15,0.75)) }; text("DO NOT GO OUTSIDE",R(50,py+660,412,34),col(0.5,0.07,0.05)); frame(R(20,py+20,472,856),col(0.2,0.17,0.13),4); text("DISTRICT 7 COUNCIL",R(110,py+800,292,24),col(0.2,0.18,0.15)) }
poster(1,col(0.8,0.78,0.72)){ text("MISSING",R(540,py+40,456,90),col(0.1,0.1,0.1)); rect(R(600,py+170,336,380),col(0.35,0.34,0.32)); c.setFillColor(col(0.14,0.13,0.13)); c.fillEllipse(in:CGRect(x:690,y:CGFloat(H-py-430),width:156,height:200)); c.fillEllipse(in:CGRect(x:640,y:CGFloat(H-py-640),width:256,height:220)); rect(R(600,py+550,336,90),col(0.8,0.78,0.72)); text("IVO MARCHETTI, 34",R(570,py+590,396,40),col(0.1,0.1,0.1)); text("LAST SEEN NEAR THE GATE",R(570,py+660,396,28),col(0.1,0.1,0.1)); for k in 0..<4 { rect(R(580,py+730+k*34,[370,340,360,200][k],10),col(0.3,0.3,0.3,0.8)) } }
poster(2,col(0.82,0.62,0.06)){ text("QUARANTINE",R(1050,py+60,460,70),col(0.05,0.04,0.02)); c.setStrokeColor(col(0.05,0.04,0.02)); c.setLineWidth(30); c.setLineJoin(.round); c.move(to:CGPoint(x:1280,y:CGFloat(H-py-190))); c.addLine(to:CGPoint(x:1450,y:CGFloat(H-py-520))); c.addLine(to:CGPoint(x:1110,y:CGFloat(H-py-520))); c.closePath(); c.strokePath(); rect(R(1266,py+300,28,120),col(0.05,0.04,0.02)); rect(R(1266,py+445,28,30),col(0.05,0.04,0.02)); text("NOISE ATTRACTS THEM",R(1060,py+600,440,44),col(0.05,0.04,0.02)); text("STAY SILENT",R(1060,py+690,440,70),col(0.45,0.05,0.03)) }
poster(3,col(0.03,0.16,0.12)){ rect(R(1560,py+30,464,836),col(0.02,0.1,0.08)); text("EXIT",R(1590,py+80,400,180),col(0.5,1,0.75)); text("OPEN",R(1590,py+340,400,150),col(1,0.25,0.2)); text("CLOSED",R(1590,py+560,400,110),col(0.9,0.85,0.7)); text("24 H",R(1640,py+740,300,90),col(1,0.75,0.3)) }
let d = c.data!.assumingMemoryBound(to:UInt8.self)
var hdr=[UInt8](repeating:0,count:18); hdr[2]=2; hdr[12]=UInt8(W&255); hdr[13]=UInt8(W>>8); hdr[14]=UInt8(H&255); hdr[15]=UInt8(H>>8); hdr[16]=32; hdr[17]=0x28
var out=Data(hdr); out.append(Data(bytes:d,count:W*H*4)); try! out.write(to:URL(fileURLWithPath:root+"/T_Signs.tga"))
