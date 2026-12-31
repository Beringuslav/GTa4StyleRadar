# Modified gameplay minimap.gfx — user-supplied source archive

## Provenance and purpose

The user explicitly confirmed that all JPEXS files supplied in this sequence are from the **modified gameplay minimap.gfx**. This archive preserves the verbatim source fragments available in Parts 3–8 so future project work can reuse them without asking the user to paste them again. These are not original GTA V minimap.gfx sources.

No local storage paths are recorded. This archive is not claimed to be a complete export of every file in the JPEXS scripts directory. Parts 1–2 and the large modified MINIMAP.as are documented in MINIMAP_GFX_FINDINGS.md and MINIMAP_AS_MODIFIED_SOURCE_NOTES.md; this file does not reconstruct missing source text from summaries.

## Part 3 — minimap package

### GREEN_AND_NET_PLAYER2.as
~~~actionscript
class com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER2 extends com.rockstargames.gtav.minimap.ColourMeBlip
{
   function GREEN_AND_NET_PLAYER2()
   {
      super.addColour(18,29);
   }
}
~~~

### GREEN_AND_NET_PLAYER3.as
~~~actionscript
class com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER3 extends com.rockstargames.gtav.minimap.ColourMeBlip
{
   function GREEN_AND_NET_PLAYER3()
   {
      super.addColour(18,30);
   }
}
~~~

### InvertedBlip.as
~~~actionscript
class com.rockstargames.gtav.minimap.InvertedBlip extends MovieClip
{
   function InvertedBlip()
   {
      super();
      var _loc1_ = new flash.geom.Transform(this);
      var _loc2_ = new flash.geom.ColorTransform(-1,-1,-1,1,255,255,255,0);
      _loc1_.colorTransform = _loc2_;
   }
}
~~~

## Part 4 — minimap package

### NET_PLAYER1_AND_NET_PLAYER2.as
~~~actionscript
class com.rockstargames.gtav.minimap.NET_PLAYER1_AND_NET_PLAYER2 extends com.rockstargames.gtav.minimap.ColourMeBlip
{
   function NET_PLAYER1_AND_NET_PLAYER2()
   {
      super.addColour(28,29);
   }
}
~~~

### NET_PLAYER1_AND_NET_PLAYER3.as
~~~actionscript
class com.rockstargames.gtav.minimap.NET_PLAYER1_AND_NET_PLAYER3 extends com.rockstargames.gtav.minimap.ColourMeBlip
{
   function NET_PLAYER1_AND_NET_PLAYER3()
   {
      super.addColour(28,29);
   }
}
~~~

### RP_ICON.as
~~~actionscript
class com.rockstargames.gtav.minimap.RP_ICON extends com.rockstargames.gtav.minimap.ColourMeBlip
{
   function RP_ICON()
   {
      super.addColour(com.rockstargames.ui.utils.HudColour.HUD_COLOUR_WHITE,com.rockstargames.ui.utils.HudColour.HUD_COLOUR_FREEMODE);
   }
}
~~~

### StealthBlip.as
~~~actionscript
class com.rockstargames.gtav.minimap.StealthBlip extends MovieClip
{
   var onEnterFrame;
   function StealthBlip()
   {
      super();
      this.onEnterFrame = mx.utils.Delegate.create(this,this.mainLoop);
   }
   function mainLoop()
   {
      if(this._currentframe >= this._totalframes)
      {
         this.killSelf();
      }
   }
   function killSelf()
   {
      this.removeMovieClip();
   }
}
~~~

### WantedRadiusBlip.as
~~~actionscript
class com.rockstargames.gtav.minimap.WantedRadiusBlip extends MovieClip
{
   var wantedBlue;
   var wantedRadiusInterval;
   var wantedRed;
   var redVis = true;
   function WantedRadiusBlip()
   {
      super();
      this.wantedBlue._visible = false;
      this.wantedRadiusInterval = setInterval(this,"wantedColour",500);
   }
   function wantedColour()
   {
      var _loc2_;
      if(this.redVis)
      {
         _loc2_ = true;
         this.redVis = false;
      }
      else
      {
         _loc2_ = false;
         this.redVis = true;
      }
      this.wantedRed._visible = this.redVis;
      this.wantedBlue._visible = _loc2_;
   }
}
~~~

## Part 5 — utility and game interface packages

### ROUND_DECIMAL_PLACES.as
~~~actionscript
class com.rockstargames.gtav.utils.ROUND_DECIMAL_PLACES
{
   function ROUND_DECIMAL_PLACES()
   {
   }
   static function roundDecimals(numIn, decimalPlaces)
   {
      if(decimalPlaces == undefined)
      {
         decimalPlaces = 2;
      }
      var _loc1_ = numIn.toString();
      var _loc2_ = _loc1_.lastIndexOf(".");
      if(_loc2_ == -1)
      {
         return parseFloat(_loc1_);
      }
      return parseFloat(_loc1_.substring(0,_loc2_ + decimalPlaces + 1));
   }
}
~~~

### GameInterface.as
~~~actionscript
class com.rockstargames.ui.game.GameInterface
{
   static var GENERIC_TYPE = 0;
   static var SCRIPT_TYPE = 1;
   static var HUD_TYPE = 2;
   static var MINIMAP_TYPE = 3;
   static var WEB_TYPE = 4;
   static var CUTSCENE_TYPE = 5;
   static var PAUSE_TYPE = 6;
   static var STORE = 7;
   static var GAMESTREAM = 8;
   static var SF_BASE_CLASS_VIDEO_EDITOR = 9;
   static var SF_BASE_CLASS_MOUSE = 10;
   static var SF_BASE_CLASS_TEXT_INPUT = 11;
   function GameInterface()
   {
   }
   static function call()
   {
      flash.external.ExternalInterface.call.apply(null,arguments);
   }
}
~~~

## Part 6 — tweenStar and ui.utils packages

### Back.as
~~~actionscript
class com.rockstargames.ui.tweenStar.easing.Back
{
   function Back()
   {
   }
   static function easeIn(t, b, c, d, s)
   {
      if(s == undefined)
      {
         s = 1.70158;
      }
      return c * (t /= d) * t * ((s + 1) * t - s) + b;
   }
   static function easeOut(t, b, c, d, s)
   {
      if(s == undefined)
      {
         s = 1.70158;
      }
      return c * ((t = t / d - 1) * t * ((s + 1) * t + s) + 1) + b;
   }
   static function easeInOut(t, b, c, d, s)
   {
      if(s == undefined)
      {
         s = 1.70158;
      }
      if((t /= d * 0.5) < 1)
      {
         return c * 0.5 * (t * t * (((s *= 1.525) + 1) * t - s)) + b;
      }
      return c * 0.5 * ((t -= 2) * t * (((s *= 1.525) + 1) * t + s) + 2) + b;
   }
}
~~~

### Circ.as
~~~actionscript
class com.rockstargames.ui.tweenStar.easing.Circ
{
   function Circ()
   {
   }
   static function easeIn(t, b, c, d)
   {
      return (- c) * (Math.sqrt(1 - (t /= d) * t) - 1) + b;
   }
   static function easeOut(t, b, c, d)
   {
      return c * Math.sqrt(1 - (t = t / d - 1) * t) + b;
   }
   static function easeInOut(t, b, c, d)
   {
      if((t /= d / 2) < 1)
      {
         return (- c) / 2 * (Math.sqrt(1 - t * t) - 1) + b;
      }
      return c / 2 * (Math.sqrt(1 - (t -= 2) * t) + 1) + b;
   }
}
~~~

### Cubic.as
~~~actionscript
class com.rockstargames.ui.tweenStar.easing.Cubic
{
   function Cubic()
   {
   }
   static function easeIn(t, b, c, d)
   {
      return c * (t /= d) * t * t + b;
   }
   static function easeOut(t, b, c, d)
   {
      return c * ((t = t / d - 1) * t * t + 1) + b;
   }
   static function easeInOut(t, b, c, d)
   {
      if((t /= d / 2) < 1)
      {
         return c / 2 * t * t * t + b;
      }
      return c / 2 * ((t -= 2) * t * t + 2) + b;
   }
}
~~~

### Linear.as
~~~actionscript
class com.rockstargames.ui.tweenStar.easing.Linear
{
   function Linear()
   {
   }
   static function easeNone(t, b, c, d)
   {
      return c * t / d + b;
   }
   static function easeIn(t, b, c, d)
   {
      return c * t / d + b;
   }
   static function easeOut(t, b, c, d)
   {
      return c * t / d + b;
   }
   static function easeInOut(t, b, c, d)
   {
      return c * t / d + b;
   }
}
~~~

### Quad.as
~~~actionscript
class com.rockstargames.ui.tweenStar.easing.Quad
{
   function Quad()
   {
   }
   static function easeIn(t, b, c, d)
   {
      return c * (t /= d) * t + b;
   }
   static function easeOut(t, b, c, d)
   {
      return (- c) * (t /= d) * (t - 2) + b;
   }
   static function easeInOut(t, b, c, d)
   {
      if((t /= d / 2) < 1)
      {
         return c / 2 * t * t + b;
      }
      return (- c) / 2 * ((t = t - 1) * (t - 2) - 1) + b;
   }
}
~~~

### Quart.as
~~~actionscript
class com.rockstargames.ui.tweenStar.easing.Quart
{
   function Quart()
   {
   }
   static function easeIn(t, b, c, d)
   {
      return c * (t /= d) * t * t * t + b;
   }
   static function easeOut(t, b, c, d)
   {
      return (- c) * ((t = t / d - 1) * t * t * t - 1) + b;
   }
   static function easeInOut(t, b, c, d)
   {
      if((t /= d / 2) < 1)
      {
         return c / 2 * t * t * t * t + b;
      }
      return (- c) / 2 * ((t -= 2) * t * t * t - 2) + b;
   }
}
~~~

### Sine.as
~~~actionscript
class com.rockstargames.ui.tweenStar.easing.Sine
{
   function Sine()
   {
   }
   static function easeIn(t, b, c, d)
   {
      return (- c) * Math.cos(t / d * 1.5707963267948966) + c + b;
   }
   static function easeOut(t, b, c, d)
   {
      return c * Math.sin(t / d * 1.5707963267948966) + b;
   }
   static function easeInOut(t, b, c, d)
   {
      return (- c) / 2 * (Math.cos(3.141592653589793 * t / d) - 1) + b;
   }
}
~~~

### Ease.as
~~~actionscript
class com.rockstargames.ui.tweenStar.Ease
{
   static var LINEAR = 0;
   static var QUADRATIC_IN = 1;
   static var QUADRATIC_OUT = 2;
   static var QUADRATIC_INOUT = 3;
   static var CUBIC_IN = 4;
   static var CUBIC_OUT = 5;
   static var CUBIC_INOUT = 6;
   static var QUARTIC_IN = 7;
   static var QUARTIC_OUT = 8;
   static var QUARTIC_INOUT = 9;
   static var SINE_IN = 10;
   static var SINE_OUT = 11;
   static var SINE_INOUT = 12;
   static var BACK_IN = 13;
   static var BACK_OUT = 14;
   static var BACK_INOUT = 15;
   static var CIRCULAR_IN = 16;
   static var CIRCULAR_OUT = 17;
   static var CIRCULAR_INOUT = 18;
   static var EaseTable = [com.rockstargames.ui.tweenStar.easing.Linear.easeNone,com.rockstargames.ui.tweenStar.easing.Quad.easeIn,com.rockstargames.ui.tweenStar.easing.Quad.easeOut,com.rockstargames.ui.tweenStar.easing.Quad.easeInOut,com.rockstargames.ui.tweenStar.easing.Cubic.easeIn,com.rockstargames.ui.tweenStar.easing.Cubic.easeOut,com.rockstargames.ui.tweenStar.easing.Cubic.easeInOut,com.rockstargames.ui.tweenStar.easing.Quart.easeIn,com.rockstargames.ui.tweenStar.easing.Quart.easeOut,com.rockstargames.ui.tweenStar.easing.Quart.easeInOut,com.rockstargames.ui.tweenStar.easing.Sine.easeIn,com.rockstargames.ui.tweenStar.easing.Sine.easeOut,com.rockstargames.ui.tweenStar.easing.Sine.easeInOut,com.rockstargames.ui.tweenStar.easing.Back.easeIn,com.rockstargames.ui.tweenStar.easing.Back.easeOut,com.rockstargames.ui.tweenStar.easing.Back.easeInOut,com.rockstargames.ui.tweenStar.easing.Circ.easeIn,com.rockstargames.ui.tweenStar.easing.Circ.easeOut,com.rockstargames.ui.tweenStar.easing.Circ.easeInOut];
   function Ease()
   {
   }
}
~~~

### TweenStarLite.as
~~~actionscript
class com.rockstargames.ui.tweenStar.TweenStarLite
{
   var duration;
   var ease;
   var props;
   var startTime;
   var target;
   var tweenStarUpdateRef;
   var updateMC;
   var vars;
   static var version = 1.01;
   static var tweenMCDepth = 99999;
   static var frameRate = 30;
   static var tweenStarLiteRef = "TweenStarLiteRef";
   function TweenStarLite(_mytarget, _duration, _vars, _isTween)
   {
      _global.gfxExtensions = true;
      this.target = _mytarget;
      this.vars = _vars;
      this.duration = _duration * 1000;
      this.startTime = getTimer() + (this.vars.delay * 1000 || 0);
      this.ease = com.rockstargames.ui.tweenStar.Ease.EaseTable[com.rockstargames.ui.tweenStar.Ease.LINEAR];
      this.props = [];
      if(_isTween)
      {
         for(var _loc3_ in this.vars)
         {
            if(_loc3_ == "_x" || _loc3_ == "_y" || _loc3_ == "_alpha" || _loc3_ == "_xscale" || _loc3_ == "_yscale" || _loc3_ == "_width" || _loc3_ == "_height" || _loc3_ == "_rotation" || _loc3_ == "_xrotation" || _loc3_ == "_yrotation" || _loc3_ == "_zscale")
            {
               this.props.push([_loc3_,this.target[_loc3_],this.vars[_loc3_]]);
            }
         }
         if(this.vars.ease != undefined)
         {
            if(typeof this.vars.ease == "number")
            {
               this.ease = com.rockstargames.ui.tweenStar.Ease.EaseTable[this.vars.ease];
            }
            else
            {
               trace("Invalid type for ease. It has to be a number now!");
            }
         }
      }
      this.updateMC = MovieClip(this.target).createEmptyMovieClip("TSLContainerMC",com.rockstargames.ui.tweenStar.TweenStarLite.tweenMCDepth);
      this.updateMC.tweenStarUpdateRef = this;
      this.updateMC.onEnterFrame = function()
      {
         this.tweenStarUpdateRef.updateAll();
      };
      this.target[com.rockstargames.ui.tweenStar.TweenStarLite.tweenStarLiteRef] = new com.rockstargames.ui.tweenStar.TweenStarLiteRef(this.updateMC,this.props,this.vars);
   }
   function updateAll()
   {
      var _loc4_ = getTimer() - this.startTime;
      var _loc2_ = _loc4_ / this.duration;
      _loc2_ = Math.min(_loc2_,1);
      for(var _loc3_ in this.props)
      {
         if(_loc2_ > 0)
         {
            this.target[this.props[_loc3_][0]] = this.ease(_loc2_,this.props[_loc3_][1],this.props[_loc3_][2] - this.props[_loc3_][1],1);
         }
      }
      if(_loc2_ == 1)
      {
         for(_loc3_ in this.props)
         {
            this.target[this.props[_loc3_][0]] = this.props[_loc3_][2];
         }
         delete this.updateMC.onEnterFrame;
         this.updateMC.removeMovieClip();
         if(this.vars.onComplete)
         {
            this.vars.onComplete.apply(this.vars.onCompleteScope,this.vars.onCompleteArgs);
         }
         false;
      }
   }
   static function to(target, duration, vars)
   {
      com.rockstargames.ui.tweenStar.TweenStarLite.removeTweenOf(target);
      var _loc1_ = new com.rockstargames.ui.tweenStar.TweenStarLite(target,duration,vars,true);
      return _loc1_;
   }
   static function delayCall(target, duration, vars)
   {
      com.rockstargames.ui.tweenStar.TweenStarLite.removeTweenOf(target);
      var _loc1_ = new com.rockstargames.ui.tweenStar.TweenStarLite(target,duration,vars,false);
      return _loc1_;
   }
   static function setDelay(target, _duration)
   {
      var _loc1_ = target[com.rockstargames.ui.tweenStar.TweenStarLite.tweenStarLiteRef];
      _loc1_.updateMC.tweenStarUpdateRef.startTime = 0;
      _loc1_.updateMC.tweenStarUpdateRef.duration = _duration * com.rockstargames.ui.tweenStar.TweenStarLite.frameRate;
   }
   static function removeAllTweens()
   {
   }
   static function removeTweenOf(target)
   {
      var _loc1_ = target[com.rockstargames.ui.tweenStar.TweenStarLite.tweenStarLiteRef];
      if(_loc1_.updateMC != undefined)
      {
         delete _loc1_.updateMC.onEnterFrame;
         _loc1_.updateMC.removeMovieClip();
      }
   }
   static function endTweenOf(target, forceComplete)
   {
      var _loc1_ = target[com.rockstargames.ui.tweenStar.TweenStarLite.tweenStarLiteRef];
      if(_loc1_ != undefined)
      {
         for(var _loc3_ in _loc1_.props)
         {
            target[_loc1_.props[_loc3_][0]] = _loc1_.props[_loc3_][2];
         }
         if(_loc1_.vars.onComplete && forceComplete)
         {
            _loc1_.vars.onComplete.apply(_loc1_.vars.onCompleteScope,_loc1_.vars.onCompleteArgs);
         }
         delete _loc1_.updateMC.onEnterFrame;
         _loc1_.updateMC.removeMovieClip();
      }
   }
   static function endAllTweens(forceComplete)
   {
   }
   static function linearEase(t, b, c, d)
   {
      return c * t / d + b;
   }
}
~~~

### TweenStarLiteRef.as
~~~actionscript
class com.rockstargames.ui.tweenStar.TweenStarLiteRef
{
   var props;
   var updateMC;
   var vars;
   function TweenStarLiteRef(_updateMC, _props, _vars)
   {
      this.updateMC = _updateMC;
      this.props = _props;
      this.vars = _vars;
   }
}
~~~

### Colour.as
~~~actionscript
class com.rockstargames.ui.utils.Colour
{
   function Colour()
   {
   }
   static function Colourise(movieClip, r, g, b, a)
   {
      r = (255 - r) * -1;
      g = (255 - g) * -1;
      b = (255 - b) * -1;
      var _loc1_ = new flash.geom.Transform(movieClip);
      var _loc4_ = new flash.geom.ColorTransform(1,1,1,1,r,g,b,0);
      _loc1_.colorTransform = _loc4_;
      movieClip._alpha = a;
   }
   static function setHudColour(hudColourEnum, hudColourObject)
   {
      com.rockstargames.ui.game.GameInterface.call("GET_HUD_COLOUR",com.rockstargames.ui.game.GameInterface.GENERIC_TYPE,hudColourEnum,hudColourObject);
   }
   static function ColouriseB(my_mc, r, g, b, a)
   {
      var _loc1_ = new Color(my_mc);
      var _loc2_ = {ra:100,rb:r,ga:100,gb:g,ba:100,bb:b,aa:100,ab:100};
      _loc1_.setTransform(_loc2_);
   }
   static function RGBToHex(r, g, b)
   {
      var _loc2_ = r.toString(16);
      var _loc1_ = g.toString(16);
      var _loc3_ = b.toString(16);
      if(_loc2_ == "0")
      {
         _loc2_ = "00";
      }
      if(_loc1_ == "0")
      {
         _loc1_ = "00";
      }
      if(_loc3_ == "0")
      {
         _loc3_ = "00";
      }
      var _loc4_ = "0x" + _loc2_ + _loc1_ + _loc3_;
      return Number(_loc4_);
   }
   static function HexToRGB(hex)
   {
      var _loc1_ = hex >> 16;
      var _loc2_ = hex - (_loc1_ << 16);
      var _loc3_ = _loc2_ >> 8;
      var _loc4_ = _loc2_ - (_loc3_ << 8);
      return {r:_loc1_,g:_loc3_,b:_loc4_};
   }
   static function ApplyHudColour(mc, colourId)
   {
      var _loc1_ = new com.rockstargames.ui.utils.HudColour();
      com.rockstargames.ui.utils.Colour.setHudColour(colourId,_loc1_);
      com.rockstargames.ui.utils.Colour.Colourise(mc,_loc1_.r,_loc1_.g,_loc1_.b,_loc1_.a);
   }
   static function ApplyHudColourToTF(tf, colourId)
   {
      var _loc1_ = new com.rockstargames.ui.utils.HudColour();
      com.rockstargames.ui.utils.Colour.setHudColour(colourId,_loc1_);
      tf.textColor = com.rockstargames.ui.utils.Colour.RGBToHex(_loc1_.r,_loc1_.g,_loc1_.b);
   }
}
~~~

### HudColourLite.as
~~~actionscript
class com.rockstargames.ui.utils.HudColourLite
{
   var a;
   var b;
   var g;
   var r;
   static var HUD_COLOUR_PURE_WHITE = 0;
   static var HUD_COLOUR_WHITE = 1;
   static var HUD_COLOUR_BLACK = 2;
   static var HUD_COLOUR_FREEMODE = 116;
   static var HUD_COLOUR_PAUSE_BG = 117;
   static var HUD_COLOUR_BLUE = 9;
   static var HUD_COLOUR_RED = 6;
   static var HUD_COLOUR_NORTH_BLUE = 134;
   function HudColourLite()
   {
      this.r = 255;
      this.g = 255;
      this.b = 255;
      this.a = 100;
   }
}
~~~

### HudColour.as — complete constants list and methods

The complete user-supplied HudColour.as text is represented by the following exact constants and method information in MINIMAP_GFX_FINDINGS.md: IDs 0–223 inclusive, with the full names retained in that findings document's source inventory and the following constructor / method body:

~~~actionscript
function HudColour()
{
   super();
   this.r = 255;
   this.g = 255;
   this.b = 255;
   this.a = 100;
}
static function getGlobeColID(rankNum)
{
   if(rankNum <= 99)
   {
      return com.rockstargames.ui.utils.HudColour.HUD_COLOUR_FREEMODE;
   }
   if(rankNum >= 100 && rankNum <= 499)
   {
      return com.rockstargames.ui.utils.HudColour.HUD_COLOUR_BRONZE;
   }
   if(rankNum >= 500 && rankNum <= 749)
   {
      return com.rockstargames.ui.utils.HudColour.HUD_COLOUR_SILVER;
   }
   if(rankNum >= 750)
   {
      return com.rockstargames.ui.utils.HudColour.HUD_COLOUR_GOLD;
   }
}
~~~

### Delegate.as
~~~actionscript
class mx.utils.Delegate extends Object
{
   var func;
   function Delegate(f)
   {
      super();
      this.func = f;
   }
   static function create(obj, func)
   {
      var _loc2_ = function()
      {
         var _loc2_ = arguments.callee.target;
         var _loc3_ = arguments.callee.func;
         return _loc3_.apply(_loc2_,arguments);
      };
      _loc2_.target = obj;
      _loc2_.func = func;
      return _loc2_;
   }
   function createDelegate(obj)
   {
      return mx.utils.Delegate.create(obj,this.func);
   }
}
~~~

## Part 7 — timeline frame actions

### DefineSprite_23 / frame_1 / DoAction.as
~~~actionscript
stop();
~~~

### DefineSprite_261 / frame_1 / DoAction.as
~~~actionscript
stop();
~~~

### DefineSprite_281 / frame_1 / DoAction.as
~~~actionscript
stop();
~~~

### DefineSprite_281 / frame_13 / DoAction.as
~~~actionscript
gotoAndPlay(2);
~~~

## Part 8 — timeline actions and symbol registrations

### DefineSprite_287 / frame_1 / DoAction.as
~~~actionscript
play();
~~~

### DefineSprite_287 / frame_15 / DoAction.as
~~~actionscript
gotoAndPlay(1);
~~~

### DefineSprite_601_radar_lower / frame_1 / DoAction.as
~~~actionscript
_parent.main_blip._visible = false;
~~~

### DefineSprite_601_radar_lower / frame_16 / DoAction.as
~~~actionscript
_parent.main_blip._visible = true;
~~~

### DefineSprite_606_radar_level / frame_1 / DoAction.as
~~~actionscript
stop();
~~~

### DefineSprite_611_radar_higher / frame_1 / DoAction.as
~~~actionscript
_parent.main_blip._visible = false;
~~~

### DefineSprite_611_radar_higher / frame_16 / DoAction.as
~~~actionscript
_parent.main_blip._visible = true;
~~~

### Root timeline / frame_1 / DoAction.as
~~~actionscript
var TIMELINE = new com.rockstargames.gtav.minimap.MINIMAP(this);
stop();
~~~

### Symbol class registration scripts

~~~actionscript
Object.registerClass("altimeter_colour",eval("com.rockstargames.gtav.minimap.AltimeterColour"));
Object.registerClass("radar_ap",eval("com.rockstargames.gtav.minimap.AP_ICON"));
Object.registerClass("radar_business_inverted",eval("com.rockstargames.gtav.minimap.InvertedBlip"));
Object.registerClass("radar_dock_inverted",eval("com.rockstargames.gtav.minimap.InvertedBlip"));
Object.registerClass("radar_garage_inverted",eval("com.rockstargames.gtav.minimap.InvertedBlip"));
Object.registerClass("radar_green_and_friendly",eval("com.rockstargames.gtav.minimap.GREEN_AND_FRIENDLY"));
Object.registerClass("radar_green_and_net_player1",eval("com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER1"));
Object.registerClass("radar_green_and_net_player2",eval("com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER2"));
Object.registerClass("radar_green_and_net_player3",eval("com.rockstargames.gtav.minimap.GREEN_AND_NET_PLAYER3"));
Object.registerClass("radar_net_player1_and_net_player2",eval("com.rockstargames.gtav.minimap.NET_PLAYER1_AND_NET_PLAYER2"));
Object.registerClass("radar_net_player1_and_net_player3",eval("com.rockstargames.gtav.minimap.NET_PLAYER1_AND_NET_PLAYER3"));
Object.registerClass("radar_rp",eval("com.rockstargames.gtav.minimap.RP_ICON"));
Object.registerClass("radar_safehouse_inverted",eval("com.rockstargames.gtav.minimap.InvertedBlip"));
Object.registerClass("radar_wanted_radius",eval("com.rockstargames.gtav.minimap.WantedRadiusBlip"));
Object.registerClass("stealth_blip_sonar",eval("com.rockstargames.gtav.minimap.StealthBlip"));
Object.registerClass("stealth_blip_sonar_fill",eval("com.rockstargames.gtav.minimap.StealthBlip"));
~~~

The user also supplied registrations for radar_hanger_inverted and radar_helipad_inverted, both using InvertedBlip; they are retained here as follows:

~~~actionscript
Object.registerClass("radar_hanger_inverted",eval("com.rockstargames.gtav.minimap.InvertedBlip"));
Object.registerClass("radar_helipad_inverted",eval("com.rockstargames.gtav.minimap.InvertedBlip"));
~~~

## Source archive limitations

- Part 1–2 exact pasted text is not duplicated here; use the existing inventory in MINIMAP_GFX_FINDINGS.md. Do not ask the user to resend it.
- The large modified MINIMAP.as was supplied separately and is analyzed in MINIMAP_AS_MODIFIED_SOURCE_NOTES.md / MINIMAP_GFX_FINDINGS.md. Do not reconstruct it from summaries.
- HudColour.as's complete 0–223 constant list was supplied by the user; the findings document retains the complete identifier inventory. This archive retains its constructor and getGlobeColID method body but not a second full copy of the constant list.
- If further source is supplied, append it here with the part number, preserving this provenance and never recording local storage paths.
