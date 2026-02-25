/**
 * PULSE — Galaxy Watch 8 Fake Data Generator (C++)
 * Compile: g++ -std=c++17 -O2 -o generate_data generate_data.cpp
 * Run:     ./generate_data
 *          ./generate_data --athlete "Sam Taylor" --days 14 --out ../sample-data
 * Requires: C++17
 */
#include <algorithm>
#include <cmath>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>
namespace fs = std::filesystem;

static const std::string DEFAULT_ATHLETE = "Jordan Rivera";
static const int         DEFAULT_DAYS    = 7;
static const std::string DEFAULT_OUT     = "../sample-data";
static const std::string DEVICE          = "Galaxy Watch 8";
static const std::string FIRMWARE        = "R900FXXU3CXA1";
static std::mt19937 RNG(42);

double gauss(double m, double s) { return m + std::normal_distribution<double>(0,s)(RNG); }
int randi(int lo, int hi) { return std::uniform_int_distribution<int>(lo,hi)(RNG); }
double randd() { return std::uniform_real_distribution<double>(0,1)(RNG); }
int clamp_i(int v, int lo, int hi) { return std::max(lo,std::min(hi,v)); }
double clamp_d(double v, double lo, double hi) { return std::max(lo,std::min(hi,v)); }
double round1(double v) { return std::round(v*10)/10.0; }
double round2(double v) { return std::round(v*100)/100.0; }

struct Date { int y,m,d; };
struct DateTime { Date dt; int h,min; };

std::string fmtDate(Date d) {
    char b[16]; snprintf(b,sizeof(b),"%04d-%02d-%02d",d.y,d.m,d.d); return b;
}
std::string fmtDT(DateTime t) {
    char b[32]; snprintf(b,sizeof(b),"%04d-%02d-%02d %02d:%02d:00",t.dt.y,t.dt.m,t.dt.d,t.h,t.min); return b;
}
Date dateMinusDays(Date base, int days) {
    struct tm t={}; t.tm_year=base.y-1900; t.tm_mon=base.m-1; t.tm_mday=base.d-days;
    mktime(&t); return {t.tm_year+1900, t.tm_mon+1, t.tm_mday};
}
Date datePlusDays(Date base, int days) { return dateMinusDays(base,-days); }
Date today() {
    time_t now=time(nullptr); struct tm*t=localtime(&now);
    return {t->tm_year+1900, t->tm_mon+1, t->tm_mday};
}
long daysBetween(Date a, Date b) {
    struct tm ta={},tb={};
    ta.tm_year=a.y-1900; ta.tm_mon=a.m-1; ta.tm_mday=a.d;
    tb.tm_year=b.y-1900; tb.tm_mon=b.m-1; tb.tm_mday=b.d;
    return (long)((mktime(&tb)-mktime(&ta))/86400);
}

template<typename T> std::string S(T v) {
    if constexpr(std::is_floating_point_v<T>) {
        std::ostringstream os; os<<std::fixed<<std::setprecision(1)<<v; return os.str();
    } else return std::to_string(v);
}
std::string S(const std::string& s) { return s; }
std::string S(const char* s) { return s; }
std::string S2(double v) {
    std::ostringstream os; os<<std::fixed<<std::setprecision(2)<<v; return os.str();
}

class CSV {
public:
    std::ofstream f;
    explicit CSV(const fs::path& p) : f(p) {}
    void header(std::initializer_list<std::string> cols) {
        bool first=true;
        for (auto& c : cols) { if(!first) f<<","; f<<c; first=false; }
        f<<"\n";
    }
    void row(const std::vector<std::string>& vals) {
        for (size_t i=0; i<vals.size(); i++) { if(i) f<<","; f<<vals[i]; }
        f<<"\n";
    }
};

std::string hrZone(int hr) {
    if(hr<100) return "Zone 1 - Rest";
    if(hr<120) return "Zone 2 - Fat Burn";
    if(hr<140) return "Zone 3 - Aerobic";
    if(hr<160) return "Zone 4 - Threshold";
    return "Zone 5 - VO2 Max";
}
std::string stressCat(int s) {
    if(s<25) return "Low"; if(s<50) return "Moderate";
    if(s<75) return "High"; return "Very High";
}
std::string bpClass(int s, int d) {
    if(s<120&&d<80) return "Normal"; if(s<130&&d<80) return "Elevated";
    if(s<140||d<90) return "High Stage 1"; return "High Stage 2";
}
std::string carotenoidLevel(double s) {
    if(s<2) return "Low"; if(s<3.5) return "Adequate";
    if(s<4.5) return "Good"; return "Excellent";
}
std::string cyclePhase(int day) {
    if(day<=5) return "Menstruation"; if(day<=13) return "Follicular";
    if(day<=16) return "Ovulation"; return "Luteal";
}

void genSteps(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"steps.csv");
    csv.header({"timestamp","date","hour","steps","daily_total","daily_goal","distance_km","athlete","device"});
    int n=0;
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        int total=clamp_i((int)gauss(10500,1800),3000,18000);
        int hourly[24]={};
        for (int h=0; h<24; h++) {
            if(h<6||h>22) continue;
            double w=std::fabs(std::sin((h-6)/16.0*M_PI))+randd()*0.3;
            hourly[h]=clamp_i((int)(w*total/10)+randi(-200,200),0,9999);
        }
        int sum=0; for(int x:hourly) sum+=x; if(sum==0) sum=1;
        for(int h=0;h<24;h++) hourly[h]=hourly[h]>0?hourly[h]*total/sum:0;
        for (int h=0; h<24; h++) {
            DateTime ts{date,h,0};
            csv.row({fmtDT(ts),fmtDate(date),S(h),S(hourly[h]),S(total),
                     S(12000),S2(total*0.000762),a,DEVICE});
            n++;
        }
    }
    std::cout<<"  \u2713 steps.csv ("<<n<<" rows)\n";
}

void genHeartRate(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"heart_rate.csv");
    csv.header({"timestamp","date","heart_rate","zone","resting_hr","hrv_ms","athlete","device"});
    int rhr=randi(54,64), n=0;
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        for (int m=0; m<1440; m+=5) {
            int h=m/60, mi=m%60; int hr;
            if(h<6||h>=23) hr=(int)gauss(rhr-5,3);
            else if(h<9) hr=(int)gauss(rhr+10,6);
            else if(h>=14&&h<16&&d%2==0) hr=(int)gauss(145,20);
            else hr=(int)gauss(rhr+15,8);
            hr=clamp_i(hr,40,200);
            std::string hrv=(h>=23||h<6)?S(clamp_i((int)gauss(62,12),20,120)):"";
            DateTime ts{date,h,mi};
            csv.row({fmtDT(ts),fmtDate(date),S(hr),hrZone(hr),S(rhr),hrv,a,DEVICE});
            n++;
        }
    }
    std::cout<<"  \u2713 heart_rate.csv ("<<n<<" rows)\n";
}

void genCalories(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"calories.csv");
    csv.header({"date","active_calories","basal_calories","total_calories","daily_goal",
                "fat_calories","carb_calories","athlete","device"});
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        int basal=randi(1400,1600), active=randi(400,1100);
        csv.row({fmtDate(date),S(active),S(basal),S(active+basal),"2500",
                 S((int)(active*.37)),S((int)(active*.63)),a,DEVICE});
    }
    std::cout<<"  \u2713 calories.csv ("<<days<<" rows)\n";
}

void genActiveMinutes(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"active_minutes.csv");
    csv.header({"date","light_minutes","moderate_minutes","vigorous_minutes",
                "total_active","goal_minutes","athlete","device"});
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        int l=randi(120,300), m=randi(40,90), v=randi(10,40);
        csv.row({fmtDate(date),S(l),S(m),S(v),S(l+m+v),"90",a,DEVICE});
    }
    std::cout<<"  \u2713 active_minutes.csv ("<<days<<" rows)\n";
}

void genEcg(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"ecg.csv");
    csv.header({"timestamp","date","rhythm","afib_detected","qrs_ms","pr_interval_ms",
                "qt_interval_ms","heart_rate_bpm","axis_degrees","classification",
                "athlete","device","firmware"});
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        DateTime ts{date,9,0};
        std::string rhy=randi(0,9)<9?"Sinus Rhythm":"Inconclusive";
        csv.row({fmtDT(ts),fmtDate(date),rhy,"false",
                 S(randi(80,100)),S(randi(120,200)),S(randi(350,440)),
                 S(randi(58,75)),S(randi(30,75)),
                 rhy=="Sinus Rhythm"?"Normal":"Inconclusive",
                 a,DEVICE,FIRMWARE});
    }
    std::cout<<"  \u2713 ecg.csv ("<<days<<" rows)\n";
}

void genSpo2(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"spo2.csv");
    csv.header({"timestamp","date","spo2_pct","mode","status","athlete","device"});
    int n=0;
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        for (int h=22; h<30; h++) {
            int ah=h%24;
            for (int m : {0,30}) {
                DateTime ts{date,ah,m};
                int spo2=clamp_i((int)gauss(97,1.2),90,100);
                csv.row({fmtDT(ts),fmtDate(date),S(spo2),"continuous_sleep",
                         spo2>=95?"Normal":"Low",a,DEVICE});
                n++;
            }
        }
        int checks=randi(2,3);
        int spot_h[]={8,9,10,11,12,13,14,15,16,17,18,19,20,21};
        int spot_m[]={0,15,30,45};
        for (int i=0; i<checks; i++) {
            int h=spot_h[randi(0,13)], m=spot_m[randi(0,3)];
            int spo2=clamp_i((int)gauss(97,.8),93,100);
            DateTime ts{date,h,m};
            csv.row({fmtDT(ts),fmtDate(date),S(spo2),"spot_check",
                     spo2>=95?"Normal":"Low",a,DEVICE});
            n++;
        }
    }
    std::cout<<"  \u2713 spo2.csv ("<<n<<" rows)\n";
}

void genSleep(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"sleep.csv");
    csv.header({"date","bedtime","wake_time","total_hours","deep_hours","rem_hours",
                "light_hours","awake_hours","sleep_score","sleep_apnea_ahi",
                "apnea_class","snoring_min","athlete","device"});
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        Date next=datePlusDays(date,1);
        double tot=clamp_d(gauss(7.2,.8),4.5,9.5);
        double deep=round1(tot*(0.18+randd()*.08));
        double rem=round1(tot*(0.20+randd()*.07));
        double awak=round1(0.1+randd()*.3);
        double light=std::max(0.5,round1(tot-deep-rem-awak));
        int score=clamp_i((int)(70+(deep/1.8)*8+(rem/1.8)*6+(tot/8)*10-awak*5+gauss(0,5)),30,100);
        double ahi=round1(std::max(0.0,gauss(3.2,1.0)));
        std::string cls=ahi<1?"None":ahi<5?"Mild":"Moderate";
        DateTime bedtime{date,22,randi(0,59)};
        DateTime wake{next,6,randi(0,59)};
        csv.row({fmtDate(date),fmtDT(bedtime),fmtDT(wake),
                 S(round1(tot)),S(deep),S(rem),S(light),S(awak),
                 S(score),S(ahi),cls,S(randi(0,40)),a,DEVICE});
    }
    std::cout<<"  \u2713 sleep.csv ("<<days<<" rows)\n";
}

void genStress(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"stress.csv");
    csv.header({"timestamp","date","stress","category","athlete","device"});
    int n=0;
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        for (int m=0; m<1440; m+=15) {
            int h=m/60, mi=m%60; int level;
            if(h<6) level=(int)gauss(20,5);
            else if((h>=9&&h<12)||(h>=14&&h<17)) level=(int)gauss(50,15);
            else level=(int)gauss(35,10);
            level=clamp_i(level,0,100);
            DateTime ts{date,h,mi};
            csv.row({fmtDT(ts),fmtDate(date),S(level),stressCat(level),a,DEVICE});
            n++;
        }
    }
    std::cout<<"  \u2713 stress.csv ("<<n<<" rows)\n";
}

void genBodyComposition(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"body_composition.csv");
    csv.header({"date","weight_kg","height_cm","bmi","body_fat_pct","muscle_mass_kg",
                "water_pct","bone_mass_kg","visceral_fat","bmr_kcal",
                "skeletal_muscle_pct","athlete","device"});
    double weight=gauss(68.5,.3);
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        weight+=(randd()-.5)*.4;
        double bmi=round1(weight/(1.72*1.72));
        double fat=round1(gauss(18.2,.3));
        double muscle=round1(weight*(1-fat/100)*.85);
        csv.row({fmtDate(date),S(round1(weight)),"172",S(bmi),S(fat),S(muscle),
                 S(round1(gauss(58,.5))),S2(gauss(2.8,.05)),
                 S(randi(3,5)),S(randi(1430,1520)),
                 S(round1(gauss(44,.3))),a,DEVICE});
    }
    std::cout<<"  \u2713 body_composition.csv ("<<days<<" rows)\n";
}

void genBloodPressure(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"blood_pressure.csv");
    csv.header({"timestamp","date","systolic_mmhg","diastolic_mmhg","pulse_bpm",
                "classification","athlete","device"});
    int hrs[]={7,8,12,18,20}; int n=0;
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        int checks=randi(2,3);
        for (int i=0; i<checks; i++) {
            int h=hrs[randi(0,4)], m=randi(0,59);
            int sys=randi(112,128), dia=randi(72,82);
            DateTime ts{date,h,m};
            csv.row({fmtDT(ts),fmtDate(date),S(sys),S(dia),
                     S(randi(60,75)),bpClass(sys,dia),a,DEVICE});
            n++;
        }
    }
    std::cout<<"  \u2713 blood_pressure.csv ("<<n<<" rows)\n";
}

void genEnergyScore(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"energy_score.csv");
    csv.header({"date","energy_score","readiness_score","recovery_score",
                "hrv_contribution","sleep_contribution","activity_balance","athlete","device"});
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        csv.row({fmtDate(date),
                 S(clamp_i((int)gauss(76,10),30,100)),
                 S(clamp_i((int)gauss(80,8),30,100)),
                 S(clamp_i((int)gauss(74,9),30,100)),
                 S(clamp_i((int)gauss(72,10),0,100)),
                 S(clamp_i((int)gauss(78,8),0,100)),
                 S(clamp_i((int)gauss(68,12),0,100)),
                 a,DEVICE});
    }
    std::cout<<"  \u2713 energy_score.csv ("<<days<<" rows)\n";
}

void genAntioxidant(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"antioxidant.csv");
    csv.header({"date","antioxidant_score","carotenoid_level","measurement_type","athlete","device"});
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        double score=clamp_d(gauss(4.2,.3),1.0,5.0);
        csv.row({fmtDate(date),S(round1(score)),carotenoidLevel(score),
                 "skin_spectroscopy",a,DEVICE});
    }
    std::cout<<"  \u2713 antioxidant.csv ("<<days<<" rows)\n";
}

void genFallDetection(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"fall_detection.csv");
    csv.header({"date","fall_events","hard_impact_events","sos_triggered","status","athlete","device"});
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        int ev=randd()<0.05?1:0;
        csv.row({fmtDate(date),S(ev),S(ev),
                 ev>0&&randd()<0.3?"true":"false",
                 ev>0?"Event Detected":"Normal",a,DEVICE});
    }
    std::cout<<"  \u2713 fall_detection.csv ("<<days<<" rows)\n";
}

void genMenstrualCycle(const std::string& a, int days, Date base, const fs::path& out) {
    CSV csv(out/"menstrual_cycle.csv");
    csv.header({"date","cycle_day","cycle_length","phase","period_active","fertile_window",
                "ovulation","next_period_days","symptom_notes","athlete","device"});
    Date cycleStart=dateMinusDays(base,13);
    for (int d=0; d<days; d++) {
        Date date=dateMinusDays(base,days-1-d);
        int cd=(int)(daysBetween(cycleStart,date)%28)+1;
        csv.row({fmtDate(date),S(cd),"28",cyclePhase(cd),
                 cd<=5?"true":"false",
                 (cd>=11&&cd<=14)?"true":"false",
                 cd==14?"true":"false",
                 S(28-cd),"",a,DEVICE});
    }
    std::cout<<"  \u2713 menstrual_cycle.csv ("<<days<<" rows)\n";
}

int main(int argc, char* argv[]) {
    std::string athlete=DEFAULT_ATHLETE;
    int days=DEFAULT_DAYS;
    fs::path outDir=DEFAULT_OUT;

    for (int i=1; i<argc-1; i++) {
        if(!strcmp(argv[i],"--athlete")) athlete=argv[++i];
        else if(!strcmp(argv[i],"--days")) days=std::stoi(argv[++i]);
        else if(!strcmp(argv[i],"--out"))  outDir=argv[++i];
    }

    fs::create_directories(outDir);
    Date base=today();

    std::cout<<"\n\U0001F3C3 PULSE Data Generator (C++)\n";
    std::cout<<"   Athlete : "<<athlete<<"\n";
    std::cout<<"   Days    : "<<days<<"\n";
    std::cout<<"   Output  : "<<fs::absolute(outDir).string()<<"\n\n";

    genSteps(athlete,days,base,outDir);
    genHeartRate(athlete,days,base,outDir);
    genCalories(athlete,days,base,outDir);
    genActiveMinutes(athlete,days,base,outDir);
    genEcg(athlete,days,base,outDir);
    genSpo2(athlete,days,base,outDir);
    genSleep(athlete,days,base,outDir);
    genStress(athlete,days,base,outDir);
    genBodyComposition(athlete,days,base,outDir);
    genBloodPressure(athlete,days,base,outDir);
    genEnergyScore(athlete,days,base,outDir);
    genAntioxidant(athlete,days,base,outDir);
    genFallDetection(athlete,days,base,outDir);
    genMenstrualCycle(athlete,days,base,outDir);

    std::cout<<"\n\u2705 Done! 14 CSV files written to: "
             <<fs::absolute(outDir).string()<<"\n";
    std::cout<<"   \u2192 Open index.html and upload these files.\n\n";
    return 0;
}
