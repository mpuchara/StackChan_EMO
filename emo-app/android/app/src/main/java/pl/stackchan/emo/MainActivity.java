package pl.stackchan.emo;

import android.app.Activity;
import android.os.Bundle;
import android.graphics.Color;
import android.net.Uri;
import android.text.InputType;
import android.view.Gravity;
import android.view.ViewGroup;
import android.widget.*;
import android.webkit.*;
import java.io.ByteArrayInputStream;
import java.nio.charset.StandardCharsets;

public class MainActivity extends Activity {
    private static final String PORT = "8080";
    private WebView web;
    private LinearLayout layout;
    private String host;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        showConnect();
    }
    static boolean privateIpv4(String s) {
        String[] parts=s.split("\\.",-1);
        if(parts.length!=4)return false;
        int[] a=new int[4];
        try {
            for(int i=0;i<4;i++){
                if(!parts[i].matches("0|[1-9][0-9]{0,2}"))return false;
                a[i]=Integer.parseInt(parts[i]);if(a[i]>255)return false;
            }
        } catch(NumberFormatException e){return false;}
        return a[0]==10 || (a[0]==172&&a[1]>=16&&a[1]<=31) || (a[0]==192&&a[1]==168);
    }
    private int dp(int n){return Math.round(n*getResources().getDisplayMetrics().density);}
    private TextView text(String s,int size){
        TextView v=new TextView(this);v.setText(s);v.setTextSize(size);v.setTextColor(Color.WHITE);
        v.setPadding(0,dp(8),0,dp(8));return v;
    }
    private Button button(String name){Button b=new Button(this);b.setText(name);return b;}
    private void destroyWeb(){
        if(web!=null){web.stopLoading();if(web.getParent() instanceof ViewGroup)((ViewGroup)web.getParent()).removeView(web);web.destroy();web=null;}
    }
    private void initLayout(){
        layout=new LinearLayout(this);layout.setOrientation(LinearLayout.VERTICAL);
        layout.setBackgroundColor(Color.rgb(16,44,56));layout.setPadding(dp(16),dp(40),dp(16),dp(16));
        setContentView(layout);
    }
    private void showConnect(){
        destroyWeb();initLayout();
        layout.addView(text("StackChan EMO",30));
        layout.addView(text("Na robocie otwórz LOCAL. Wpisz pokazany adres IP. Telefon i robot muszą być w tej samej sieci Wi-Fi.",16));
        EditText input=new EditText(this);input.setSingleLine(true);input.setTextColor(Color.WHITE);
        input.setInputType(InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_URI);
        input.setText(getPreferences(MODE_PRIVATE).getString("host","192.168.4.1"));
        input.setHint("192.168.4.1");layout.addView(input);
        Button connect=button("Połącz");layout.addView(connect);
        connect.setOnClickListener(v->{String candidate=input.getText().toString().trim();if(!privateIpv4(candidate)){input.setError("Wpisz lokalny adres IPv4, np. 192.168.1.20");return;}
            getPreferences(MODE_PRIVATE).edit().putString("host",candidate).apply();openRobot(candidate);});
        layout.addView(text("Pierwsze uruchomienie: połącz telefon z zabezpieczonym hotspotem robota, następnie użyj 192.168.4.1. Kod dostępu wpiszesz w panelu. Nie udostępniaj portu robota w internecie.",14));
    }
    private boolean allowed(Uri url){return "http".equals(url.getScheme())&&host.equals(url.getHost())&&url.getPort()==8080&&url.getUserInfo()==null;}
    private void openRobot(String candidate){
        host=candidate;initLayout();
        Button back=button("Zmień adres robota");layout.addView(back);back.setOnClickListener(v->showConnect());
        web=new WebView(this);layout.addView(web,new LinearLayout.LayoutParams(-1,0,1));
        WebSettings settings=web.getSettings();settings.setJavaScriptEnabled(true);settings.setDomStorageEnabled(false);
        settings.setAllowFileAccess(false);settings.setAllowContentAccess(false);settings.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
        settings.setJavaScriptCanOpenWindowsAutomatically(false);settings.setSupportMultipleWindows(false);
        web.setWebViewClient(new WebViewClient(){
            @Override public boolean shouldOverrideUrlLoading(WebView w,WebResourceRequest request){return !allowed(request.getUrl());}
            @Override public WebResourceResponse shouldInterceptRequest(WebView w,WebResourceRequest request){
                if(allowed(request.getUrl()))return null;
                return new WebResourceResponse("text/plain","UTF-8",new ByteArrayInputStream("Blocked".getBytes(StandardCharsets.UTF_8)));
            }
        });
        web.loadUrl("http://"+host+":"+PORT+"/");
    }
    @Override public void onBackPressed(){if(web!=null)showConnect();else super.onBackPressed();}
    @Override protected void onDestroy(){destroyWeb();super.onDestroy();}
}
