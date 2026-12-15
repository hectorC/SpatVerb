#pragma once
#include "Instrument.h"
#include "EvolutionPreview.h"

namespace ui {
// Parameter illustrations run entirely on the message thread.
struct Readout {
    Graphics& g;
    Model& model;
    const Colour cream{0xfff8dbaa},grid{0xff503a25},screen{0xff171512};
    const Colour colours[3]={cream,amber,copper};
    Box head,plot,foot;
    Readout(Graphics& graphics,Model& m,Box bounds):g(graphics),model(m){
        auto frame=bounds.toFloat().reduced(.5f);
        g.setGradientFill(ColourGradient(Colour(0xff302417),frame.getCentre(),screen,frame.getTopLeft(),true));
        g.fillRoundedRectangle(frame,7);g.setColour(line);g.drawRoundedRectangle(frame,7,1);
        auto area=bounds.reduced(16,0);
        head=area.removeFromTop(46);
        foot=area.removeFromBottom(bounds.getHeight()<300?57:69);
        g.setColour(grid);g.fillRect(foot.withHeight(1));
        plot=area.reduced(0,6);
    }
    float v(const String& id) const {return model.get(id);}
    void label(String s,Box b,Colour c,int align=Justification::centredLeft,float size=10){
        g.setColour(c);g.setFont(type(size,true,false,.08f));
        g.drawText(s.toUpperCase(),b,align);
    }
    void value(String s,Box b,Colour c,float size=13,int align=Justification::centredRight){
        g.setColour(c);g.setFont(type(size,false,true));
        g.drawText(s,b,align);
    }
    void title(String s,String mode){
        g.setColour(amber);font(g,14,true);
        g.drawText(s,head,Justification::centredLeft);
        label(mode,head,amber,Justification::centredRight);
    }
    void metric(int i,String name,String s,int count=3){
        int w=foot.getWidth()/count;
        auto b=Box(foot.getX()+i*w,foot.getY(),w,foot.getHeight()).reduced(0,(foot.getHeight()-39)/2);
        if(i){g.setColour(grid);g.fillRect(b.withWidth(1));}
        b.reduce(w<112?6:11,0);
        auto c=colours[count==2?i*2:i];
        label(name,b.removeFromTop(15),c);
        auto size=w<112?15.f:17.f;
        value(s,b,c,jmin(size,b.getWidth()/jmax(1.f,s.length()*.6f)),Justification::centredLeft);
    }
    void graphGrid(Box b,int nx,int ny){
        g.setColour(grid);float dash[]={2,2};
        for(int i=0;i<=nx;i++){
            float x=b.getX()+float(i*b.getWidth())/nx;
            g.drawDashedLine({x,float(b.getY()),x,float(b.getBottom())},dash,2);
        }
        for(int i=0;i<=ny;i++){
            float y=b.getY()+float(i*b.getHeight())/ny;
            g.drawDashedLine({float(b.getX()),y,float(b.getRight()),y},dash,2);
        }
    }
    void bands(const sv::Bands& times){
        int i=0;
        for(auto name:{"Bass","Mid","Treble"}){
            metric(i,name,String(times[i],2)+" s");++i;
        }
    }
    void absorption(const sv::Geometry& room,const sv::Bands& times,bool physical){
        title("Surface absorption",physical?"Physical RT60":"Manual RT60");
        auto b=plot;
        auto top=b.removeFromTop(18);
        top.removeFromLeft(58);
        auto w=top.getWidth()/3;
        int k=0;
        for(auto band:{"Bass","Mid","Treble"})label(band,top.removeFromLeft(w),colours[k++],Justification::centred);
        int h=b.getHeight()/6,i=0;
        for(auto faceName:{"Rear","Front","Right","Left","Floor","Ceiling"}){
            auto r=b.removeFromTop(h);
            font(g,12);g.setColour(ink);g.drawText(faceName,r.removeFromLeft(58),Justification::centredLeft);
            auto a=room.coefficients(i++);
            for(int j=0;j<3;j++){
                auto cell=r.removeFromLeft(w).reduced(3,0);
                auto n=cell.removeFromRight(w<100?40:46);
                auto track=cell.withSizeKeepingCentre(cell.getWidth(),5);
                g.setColour(grid);g.fillRect(track);
                g.setColour(colours[j]);g.fillRect(track.withWidth(roundToInt(a[j]*track.getWidth())));
                value(number(a[j]*100)+"%",n,colours[j],11);
            }
        }
        bands(times);
    }
    void arrivals(const sv::ImageSet& images,double rate,bool mutedEarly){
        title("Early reflections",mutedEarly?"Muted":"Relative level");
        float end=1,first=1e6f,maxLevel=1.e-8f;
        auto ms=[&](const sv::Image& p){return float((p.delay+p.fraction)*1000/rate);};
        for(int i=0;i<images.count;i++){
            auto& p=images.paths[i];
            first=jmin(first,ms(p));end=jmax(end,ms(p));
            maxLevel=jmax(maxLevel,p.pressure*jmax(1.f,p.bass,p.high));
        }
        auto area=plot.withTrimmedRight(19);
        auto axis=area.removeFromBottom(23);
        axis.removeFromLeft(51);
        float step=end>400?100.f:end>100?25.f:end>40?10.f:5.f;
        end=std::ceil(end/step)*step;
        for(int k=0;k<3;k++){
            auto r=area.removeFromTop((area.getHeight())/(3-k));
            label(k==0?"Bass":k==1?"Mid":"Treble",r.removeFromLeft(51),colours[k]);
            graphGrid(r,4,1);
            g.setColour(colours[k]);
            for(int i=0;i<images.count;i++){
                auto& p=images.paths[i];
                float x=r.getX()+ms(p)*r.getWidth()/end;
                float level=p.pressure*(k==0?p.bass:k==1?1.f:p.high)/maxLevel;
                g.drawLine(x,r.getBottom()-1.f,x,r.getBottom()-1-level*(r.getHeight()-4),2.f);
            }
        }
        for(int i=0;i<=4;i++)
            value(number(i*end/4)+(i==4?" ms":""),Box(axis.getX()+i*axis.getWidth()/4-27,axis.getY(),54,22),
                  muted,10.5f,Justification::centred);
        if(!images.count){
            g.setColour(ink);font(g,13);g.drawText("No reflecting surfaces",plot,Justification::centred);
        }
        metric(0,"First",images.count?number(first)+" ms":text("—"));
        metric(1,"Paths",String(images.count));
        metric(2,"Source cue",model.formatted("roomMemory"));
    }
    void texture(){
        title("Tail texture",v("freeze")?"Frozen":"Illustration");
        float grain=v("texture")*.01f,diffusion=v("diffuse")*.01f;
        float motion=v("motion")*.01f,speed=v("speed");
        auto area=plot.reduced(5,0);
        auto lower=area.removeFromBottom(area.getHeight()/3);
        auto upper=area.withTrimmedBottom(12);
        graphGrid(upper,6,4);
        int lines=jmax(2,roundToInt((.2f+.8f*diffusion)*(1-.8f*grain)*upper.getWidth()*.85f));
        for(int i=0;i<lines;++i){
            float t=float(i)/lines;
            float h=.48f*upper.getHeight()*std::exp(-2.8f*t)*(.28f+.7f*std::abs(std::sin(187.4f*i+1)));
            float x=upper.getX()+t*upper.getWidth();
            g.setColour(amber.interpolatedWith(copper,t));g.drawLine(x,upper.getCentreY()-h,x,upper.getCentreY()+h,1.5f);
        }
        auto key=lower.removeFromLeft(60);
        label("Motion",key.withTrimmedBottom(15),cream);
        value("5 s",key.withTrimmedTop(15),muted,11,Justification::centredLeft);
        graphGrid(lower,5,2);
        Path wave;
        for(int i=0;i<=240;i++){
            float q=i/240.f;
            float y=lower.getCentreY()-.44f*lower.getHeight()*motion*std::sin(q*MathConstants<float>::twoPi*5*speed);
            float x=lower.getX()+q*lower.getWidth();
            if(i)wave.lineTo(x,y);else wave.startNewSubPath(x,y);
        }
        g.setColour(cream);g.strokePath(wave,PathStrokeType(1.6f));
        metric(0,"Diffusion",model.formatted("diffuse"));
        metric(1,"Pitch drift",model.formatted("modulation"));
        metric(2,"Cycle",motion?number(1.f/speed)+" s":"Off");
    }
    void tone(const sv::Bands& times,bool physical){
        bool on=v("colour")>0;
        title("Vertical tone",on?"Treble gain":"Bypassed");
        auto b=plot.withTrimmedTop(4).withTrimmedBottom(22);
        auto ticks=b.removeFromBottom(26).withTrimmedLeft(68).withTrimmedRight(68);
        for(int i=0;i<=3;i++){
            int db=i*6-12;
            value((db>0?"+":"")+String(db),Box(ticks.getX()+ticks.getWidth()*i/3-16,ticks.getY(),32,22),muted,11,Justification::centred);
        }
        for(int i=0;i<2;i++){
            auto r=b.removeFromTop(b.getHeight()/(2-i));
            auto c=on?colours[2*i]:muted;
            label(i?"Below":"Above",r.removeFromLeft(68),c);
            float db=on?v(i?"lower":"upper"):0.f;
            value(number(db)+" dB",r.removeFromRight(68),c);
            graphGrid(r,3,2);
            float zero=r.getX()+r.getWidth()*2.f/3,level=zero+db*r.getWidth()/18;
            int cy=r.getCentreY();
            g.setColour(c.withAlpha(.2f));g.fillRect(jmin(zero,level),cy-10.f,std::abs(zero-level),20.f);
            g.setColour(c);g.drawLine(zero,cy,level,cy,2);g.fillEllipse(level-4,cy-4.f,8,8);
            g.setColour(cream);g.drawVerticalLine(roundToInt(zero),r.getY(),r.getBottom());
        }
        label(physical?"Physical decay":"Manual decay",plot.withTop(plot.getBottom()-18),muted,Justification::centred);
        bands(times);
    }
    void evolution(const EvolutionPreview& motion,bool decay){
        float above=motion.above,below=motion.below;
        float expand=motion.duration,end=jmax(above,below);
        metric(0,"Above",String(above,2)+" s");
        metric(1,"Expansion",expand==0?"Off":expand<.005f?"<0.01 s":number(expand)+" s");
        metric(2,"Below",String(below,2)+" s");
        if(!decay) return spatialImage(motion,true);
        title("Midrange decay",{});
        auto r=plot.reduced(9,0);
        auto ticks=r.removeFromBottom(25);
        auto legend=r.removeFromTop(23);
        label("Above",legend,cream);label("Below",legend,copper,Justification::centredRight);
        graphGrid(r,4,4);
        if(expand>0){
            float x=r.getX()+r.getWidth()*expand/end;
            g.setColour(amber.withAlpha(.1f));g.fillRect(float(r.getX()),float(r.getY()),x-r.getX(),float(r.getHeight()));
            g.setColour(amber);g.drawVerticalLine(roundToInt(x),r.getY(),r.getBottom());
        }
        for(int i=0;i<2;i++){
            float duration=i?below:above;
            Path p;p.startNewSubPath(r.getX(),r.getY());
            for(int j=1;j<=120;j++){
                float t=j/120.f;
                p.lineTo(r.getX()+r.getWidth()*t*duration/end,r.getY()+r.getHeight()*(1-std::pow(10.f,-t))/.9f);
            }
            g.setColour(colours[2*i]);
            if(above==below && i){float dash[]={5,5};Path stroke;PathStrokeType(2).createDashedStroke(stroke,p,dash,2);g.fillPath(stroke);}
            else g.strokePath(p,PathStrokeType(2));
        }
        for(int i=0;i<=4;i++){
            auto rect=Box(ticks.getX()+ticks.getWidth()*i/4-23,ticks.getY(),46,22);
            value(number(i*.25f*end)+(i==4?" s":""),rect,muted,11,Justification::centred);
        }
    }
    void spatialImage(const EvolutionPreview& motion,bool evolution){
        title("Spatial Image",{});
        label("Illustration",head.withTrimmedLeft(103),muted,Justification::centredLeft,9);
        float angle=v("sway"),swing=motion.swing(angle);
        SpatialImage image(motion,swing,v("startAz"),v("startEl"),v("focusTone"),
                           v("bias"),v("azimuth"),v("elevation"),v("height"),v("spread"));
        // Reserve the same strip on both tabs so the globe never jumps.
        auto guide=plot.removeFromBottom(26).reduced(5,0);
        sphere(image);
        if(!evolution){
            metric(0,"Rotation",model.formatted("yaw"));
            metric(1,"Tilt",model.formatted("pitch"));
            metric(2,"Roll",model.formatted("roll"));
            auto left=guide.removeFromLeft(guide.getWidth()/2);
            float y=float(guide.getCentreY());
            g.setColour(motion.duration>0?amber:line);
            g.fillEllipse(left.getCentreX()-61.f,y-3,6,6);
            label("Start direction",left.withTrimmedLeft(left.getWidth()/2-50),motion.duration>0?cream:muted,Justification::centredLeft,9);
            g.setColour(image.blend>0?cream:line);
            g.drawEllipse(guide.getCentreX()-55.f,y-4,8,8,1.5f);
            label("Spatial Focus",guide.withTrimmedLeft(guide.getWidth()/2-41),image.blend>0?cream:muted,Justification::centredLeft,9);
            return;
        }
        label("Sway",guide.removeFromLeft(48),muted);
        value(!angle?"Off":v("freeze")?"Paused":number(1.f/v("swayRate"))+" s / cycle",
              guide.removeFromRight(105),angle?cream:muted,12);
        auto track=guide.toFloat().reduced(6,0);
        float mid=track.getCentreX(),y=track.getCentreY(),scale=track.getWidth()/360;
        g.setColour(line);g.drawLine(track.getX(),y,track.getRight(),y,1.5f);
        g.setColour(muted);g.drawLine(mid,y-4,mid,y+4,1);
        if(angle>0){
            g.setColour(amber);g.drawLine(mid-angle*scale,y,mid+angle*scale,y,2);
            g.setColour(cream);g.fillEllipse(mid-swing*scale-4,y-4,8,8);
        }
    }
    void sphere(const SpatialImage& image){
        constexpr float rad=SpatialImage::rad;
        float radius=jmin(plot.getWidth()*.33f,plot.getHeight()*.45f);
        auto centre=plot.getCentre().toFloat();
        float roll=v("roll")*rad,pitch=v("pitch")*rad,yaw=v("yaw")*rad;
        auto rotate=[](float& a,float& b,float angle){
            float old=a;
            a=a*std::cos(angle)-b*std::sin(angle);b=old*std::sin(angle)+b*std::cos(angle);
        };
        auto project=[&](SpatialImage::Direction direction){
            float amount=image.energy(direction);
            auto [u,l,h]=direction;
            rotate(l,h,roll);rotate(u,h,pitch);rotate(u,l,yaw);
            float r=radius*std::sqrt(jmax(0.f,amount));
            return Point<float>(centre.x-l*r,centre.y-(.46f*u+.888f*h)*r);
        };
        auto point=[&](float longitude,float latitude){
            float xy=std::cos(latitude);
            return project({std::cos(longitude)*xy,std::sin(longitude)*xy,std::sin(latitude)});
        };
        g.setColour(grid);g.drawEllipse(Rectangle<float>(radius*2,radius*2).withCentre(centre),1);
        for(int i=-3;i<=3;i++){
            g.drawLine(centre.x-radius*1.25f,centre.y+i*radius*.33f,centre.x+radius*1.25f,centre.y+i*radius*.33f);
        }
        for(int i=0;i<24;i++){
            Path p;
            for(int j=-30;j<=30;j++){
                auto pt=point(i*15*rad,j*3*rad);
                if(j==-30)p.startNewSubPath(pt);else p.lineTo(pt);
            }
            g.setColour(amber.withAlpha(.34f));g.strokePath(p,PathStrokeType(1));
        }
        for(int j=-6;j<=6;j++){
            Path p;
            for(int i=0;i<=96;i++){
                auto pt=point(i*MathConstants<float>::twoPi/96,j*13*rad);
                if(i==0)p.startNewSubPath(pt);else p.lineTo(pt);
            }
            g.setColour(j==0?cream:(j<0?copper:amber).withAlpha(.8f));g.strokePath(p,PathStrokeType(j==0?2.f:1.1f));
        }
        if(image.blend>0){
            auto target=project(image.focus);
            float opacity=jmin(1.f,std::sqrt(image.blend)*4);
            g.setColour(Colours::black.withAlpha(opacity));g.fillEllipse(target.x-5,target.y-5,10,10);
            g.setColour(cream.withAlpha(opacity));g.drawEllipse(target.x-5,target.y-5,10,10,2);
        }
        if(image.expansion>0){
            auto start=project(image.start);
            float opacity=std::sqrt(image.expansion*(1-image.blend));
            g.setColour(Colours::black.withAlpha(opacity));g.fillEllipse(start.x-4,start.y-4,8,8);
            g.setColour(amber.withAlpha(opacity));g.fillEllipse(start.x-3,start.y-3,6,6);
        }
        label("L",plot,muted);label("R",plot,muted,Justification::centredRight);
    }
};
}
